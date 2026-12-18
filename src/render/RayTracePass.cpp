#include "render/RayTracePass.h"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "render/shader.h"

namespace
{
    const int kGrid = 16;       // grid cells per side
    const float kCell = 200.0f; // cell size in world units (grid covers 3200 x 3200)
    const int kCapacity = 64;   // primitives stored per cell
    const size_t kMaxPrims = 8192;

    struct Prim
    {
        glm::vec3 base;
        float type; // 0 box, 1 cone, 2 upside-down cone
        glm::vec3 size;
        float yaw;
        glm::vec3 colour;
        glm::vec4 bound; // bounding sphere
    };

    GLuint makeTexture(GLint internalFormat, GLenum format, int w, int h, GLint filter)
    {
        GLuint tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, w, h, 0, format, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        return tex;
    }
} // namespace

bool RayTracePass::init(const std::string &shaderDir, int width, int height)
{
    const std::string vert = shaderDir + "/fullscreen.vert";
    traceProg_ = LoadShadersFromFile(vert.c_str(), (shaderDir + "/raytrace.frag").c_str());
    blurProg_ = LoadShadersFromFile(vert.c_str(), (shaderDir + "/ssao_blur.frag").c_str());
    if (!traceProg_ || !blurProg_)
    {
        std::cerr << "RayTracePass: failed to load shaders." << std::endl;
        return false;
    }
    glGenVertexArrays(1, &vao_);

    primTex_ = makeTexture(GL_RGBA32F, GL_RGBA, 4, 1, GL_NEAREST);
    cellTex_ = makeTexture(GL_R32F, GL_RED, kCapacity, kGrid * kGrid, GL_NEAREST);

    width_ = std::max(1, width);
    height_ = std::max(1, height);
    createTargets();
    return true;
}

void RayTracePass::createTargets()
{
    poolTex_ = makeTexture(GL_RGBA16F, GL_RGBA, width_, height_, GL_LINEAR);
    rawShadowTex_ = makeTexture(GL_RG16F, GL_RG, width_, height_, GL_LINEAR);
    blurTex_ = makeTexture(GL_RG16F, GL_RG, width_, height_, GL_LINEAR);

    glGenFramebuffers(1, &rtFbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, rtFbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, poolTex_, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, rawShadowTex_, 0);
    const GLenum bufs[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2, bufs);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "RayTracePass: trace framebuffer is not complete." << std::endl;

    glGenFramebuffers(1, &blurFbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, blurFbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, blurTex_, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "RayTracePass: blur framebuffer is not complete." << std::endl;

    mirrorTex_ = makeTexture(GL_RGBA16F, GL_RGBA, width_, height_, GL_LINEAR);
    glGenRenderbuffers(1, &mirrorDepth_);
    glBindRenderbuffer(GL_RENDERBUFFER, mirrorDepth_);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width_, height_);
    glGenFramebuffers(1, &mirrorFbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, mirrorFbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, mirrorTex_, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, mirrorDepth_);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "RayTracePass: mirror framebuffer is not complete." << std::endl;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void RayTracePass::destroyTargets()
{
    if (rtFbo_)
        glDeleteFramebuffers(1, &rtFbo_);
    if (blurFbo_)
        glDeleteFramebuffers(1, &blurFbo_);
    if (poolTex_)
        glDeleteTextures(1, &poolTex_);
    if (rawShadowTex_)
        glDeleteTextures(1, &rawShadowTex_);
    if (blurTex_)
        glDeleteTextures(1, &blurTex_);
    rtFbo_ = blurFbo_ = poolTex_ = rawShadowTex_ = blurTex_ = 0;
    if (mirrorFbo_)
        glDeleteFramebuffers(1, &mirrorFbo_);
    if (mirrorTex_)
        glDeleteTextures(1, &mirrorTex_);
    if (mirrorDepth_)
        glDeleteRenderbuffers(1, &mirrorDepth_);
    mirrorFbo_ = mirrorTex_ = mirrorDepth_ = 0;
}

void RayTracePass::resize(int width, int height)
{
    width = std::max(1, width);
    height = std::max(1, height);
    if (width == width_ && height == height_)
        return;
    destroyTargets();
    width_ = width;
    height_ = height;
    createTargets();
}

// Flattens the props around 'centre' into primitives and bins them into the grid.
// Rebuilt only when the grid origin moves to a new cell or the prop set changes.
void RayTracePass::updateScene(const std::vector<Prop> &props, const glm::vec3 &centre)
{
    const glm::vec2 origin = glm::vec2(std::floor(centre.x / kCell) - kGrid / 2,
                                       std::floor(centre.z / kCell) - kGrid / 2) *
                             kCell;
    if (built_ && origin == origin_ && props.size() == propCount_)
        return;
    built_ = true;
    origin_ = origin;
    propCount_ = props.size();

    const glm::vec2 lo = origin_;
    const glm::vec2 hi = origin_ + glm::vec2(kGrid * kCell);
    std::vector<Prim> prims;

    auto add = [&](const Prop &p, const glm::vec3 &off, const glm::vec3 &size, int type, const glm::vec3 &colour)
    {
        const float c = std::cos(p.yawRadians), s = std::sin(p.yawRadians);
        Prim q;
        q.base = p.position + glm::vec3(off.x * c + off.z * s, off.y, -off.x * s + off.z * c);
        q.type = static_cast<float>(type);
        q.size = size;
        q.yaw = p.yawRadians;
        q.colour = colour;
        const float dir = (type == 2) ? -1.0f : 1.0f;
        const float radius = (type == 0) ? 0.5f * glm::length(size)
                                         : std::sqrt(0.25f * size.x * size.x + 0.25f * size.y * size.y);
        q.bound = glm::vec4(q.base + glm::vec3(0.0f, dir * 0.5f * size.y, 0.0f), radius);
        if (q.bound.x + radius < lo.x || q.bound.x - radius > hi.x ||
            q.bound.z + radius < lo.y || q.bound.z - radius > hi.y)
            return;
        if (prims.size() < kMaxPrims)
            prims.push_back(q);
    };

    // Same parts and sizes as WorldRenderer::render
    for (const Prop &p : props)
    {
        const float s = p.scale;
        switch (p.type)
        {
        case PropType::Peak:
            add(p, {0, 0, 0}, {60 * s, 110 * s, 60 * s}, 1, {0.45f, 0.48f, 0.52f});
            add(p, {0, 71.5f * s, 0}, {21.8f * s, 39.3f * s, 21.8f * s}, 1, {0.95f, 0.96f, 0.98f});
            break;
        case PropType::Pine:
            add(p, {0, 0, 0}, {5 * s, 22 * s, 5 * s}, 0, {0.35f, 0.25f, 0.18f});
            add(p, {0, 14 * s, 0}, {28 * s, 70 * s, 28 * s}, 1, {0.18f, 0.38f, 0.27f});
            add(p, {0, 45 * s, 0}, {20 * s, 45 * s, 20 * s}, 1, {0.22f, 0.44f, 0.31f});
            break;
        case PropType::Pagoda:
            add(p, {0, 0, 0}, {30 * s, 22 * s, 30 * s}, 0, {0.85f, 0.80f, 0.68f});
            add(p, {0, 22 * s, 0}, {50 * s, 14 * s, 50 * s}, 1, {0.45f, 0.18f, 0.15f});
            add(p, {0, 36 * s, 0}, {22 * s, 20 * s, 22 * s}, 0, {0.85f, 0.80f, 0.68f});
            add(p, {0, 56 * s, 0}, {40 * s, 12 * s, 40 * s}, 1, {0.45f, 0.18f, 0.15f});
            add(p, {0, 68 * s, 0}, {10 * s, 26 * s, 10 * s}, 1, {0.85f, 0.70f, 0.25f});
            break;
        case PropType::FloatingRock:
            add(p, {0, 0, 0}, {60 * s, 12 * s, 60 * s}, 0, {0.50f, 0.52f, 0.50f});
            add(p, {0, 12 * s, 0}, {60 * s, 3 * s, 60 * s}, 0, {0.35f, 0.55f, 0.40f});
            add(p, {0, 0, 0}, {56 * s, 60 * s, 56 * s}, 2, {0.42f, 0.40f, 0.38f});
            break;
        case PropType::Lantern:
            add(p, {0, 0, 0}, {8 * s, 12 * s, 8 * s}, 0, {1.0f, 0.75f, 0.35f});
            break;
        case PropType::Boulder:
            add(p, {-3 * s, -2 * s, 0}, {25 * s, 15 * s, 22 * s}, 1, {0.43f, 0.47f, 0.43f});
            add(p, {7 * s, -1 * s, 4 * s}, {15 * s, 10 * s, 17 * s}, 1, {0.50f, 0.53f, 0.47f});
            break;
        case PropType::Bamboo:
            for (int i = 0; i < 3; ++i)
            {
                const glm::vec3 o[3] = {{-4, 0, -2}, {3, 0, 2}, {0, 0, -5}};
                const float h = (35.0f + 7.0f * i) * s;
                add(p, o[i] * s, {1.8f * s, h, 1.8f * s}, 0, {0.29f, 0.46f, 0.19f});
                add(p, o[i] * s + glm::vec3(0, h * 0.55f, 0), {13 * s, 16 * s, 11 * s}, 1, {0.19f, 0.37f, 0.18f});
            }
            break;
        case PropType::Bush:
            add(p, {-4 * s, -1 * s, 0}, {18 * s, 12 * s, 17 * s}, 1, {0.23f, 0.37f, 0.18f});
            add(p, {5 * s, -1 * s, 3 * s}, {15 * s, 9 * s, 14 * s}, 1, {0.30f, 0.43f, 0.22f});
            break;
        case PropType::StonePillar:
            add(p, {0, -2 * s, 0}, {15 * s, 5 * s, 15 * s}, 0, {0.48f, 0.49f, 0.43f});
            add(p, {0, 3 * s, 0}, {8 * s, 27 * s, 8 * s}, 0, {0.48f, 0.49f, 0.43f});
            add(p, {0, 30 * s, 0}, {13 * s, 3 * s, 13 * s}, 0, {0.48f, 0.49f, 0.43f});
            break;
        }
    }

    // Bin every primitive into each grid cell its bounding circle overlaps
    std::vector<float> cells(static_cast<size_t>(kGrid) * kGrid * kCapacity, -1.0f);
    std::vector<int> counts(kGrid * kGrid, 0);
    for (size_t i = 0; i < prims.size(); ++i)
    {
        const glm::vec4 &b = prims[i].bound;
        const int x0 = std::max(0, static_cast<int>(std::floor((b.x - b.w - origin_.x) / kCell)));
        const int x1 = std::min(kGrid - 1, static_cast<int>(std::floor((b.x + b.w - origin_.x) / kCell)));
        const int z0 = std::max(0, static_cast<int>(std::floor((b.z - b.w - origin_.y) / kCell)));
        const int z1 = std::min(kGrid - 1, static_cast<int>(std::floor((b.z + b.w - origin_.y) / kCell)));
        for (int z = z0; z <= z1; ++z)
            for (int x = x0; x <= x1; ++x)
            {
                const int ci = z * kGrid + x;
                if (counts[ci] < kCapacity)
                    cells[static_cast<size_t>(ci) * kCapacity + counts[ci]++] = static_cast<float>(i);
            }
    }

    // Upload: 4 texels (16 floats) per primitive
    std::vector<float> data;
    data.reserve(std::max<size_t>(prims.size(), 1) * 16);
    for (const Prim &q : prims)
    {
        const float row[16] = {q.base.x, q.base.y, q.base.z, q.type,
                               q.size.x, q.size.y, q.size.z, q.yaw,
                               q.colour.r, q.colour.g, q.colour.b, 0.0f,
                               q.bound.x, q.bound.y, q.bound.z, q.bound.w};
        data.insert(data.end(), row, row + 16);
    }
    if (data.empty())
        data.assign(16, 0.0f);

    glBindTexture(GL_TEXTURE_2D, primTex_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 4, static_cast<GLsizei>(data.size() / 16), 0,
                 GL_RGBA, GL_FLOAT, data.data());
    glBindTexture(GL_TEXTURE_2D, cellTex_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, kCapacity, kGrid * kGrid, 0, GL_RED, GL_FLOAT, cells.data());
    glBindTexture(GL_TEXTURE_2D, 0);
}

void RayTracePass::compute(GLuint depthTexture, const glm::mat4 &invViewProj, const glm::vec3 &cameraPos,
                           const glm::vec3 &sunTravelDirection, const glm::vec3 &botFeet, float botHeight, float time)
{
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glBindVertexArray(vao_);

    // 1. Trace: soft shadows + pool reflections
    glBindFramebuffer(GL_FRAMEBUFFER, rtFbo_);
    glViewport(0, 0, width_, height_);
    glUseProgram(traceProg_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, depthTexture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, primTex_);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, cellTex_);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, mirrorTex_);

    auto loc = [&](const char *name)
    { return glGetUniformLocation(traceProg_, name); };
    const glm::vec3 toSun = -glm::normalize(sunTravelDirection);
    glUniform1i(loc("depthTex"), 0);
    glUniform1i(loc("primTex"), 1);
    glUniform1i(loc("cellTex"), 2);
    glUniformMatrix4fv(loc("invViewProj"), 1, GL_FALSE, &invViewProj[0][0]);
    glUniform3fv(loc("cameraPos"), 1, &cameraPos[0]);
    glUniform3fv(loc("toSun"), 1, &toSun[0]);
    glUniform1f(loc("sunRadius"), sunAngularRadius);
    glUniform2f(loc("gridOrigin"), origin_.x, origin_.y);
    glUniform1f(loc("cellSize"), kCell);
    glUniform1i(loc("gridSize"), kGrid);
    glUniform1i(loc("cellCapacity"), kCapacity);
    glUniform4f(loc("botInfo"), botFeet.x, botFeet.y, botFeet.z, botHeight);
    glUniform2f(loc("texel"), 1.0f / width_, 1.0f / height_);
    glUniform1f(loc("time"), time);
    glUniform3fv(loc("fogColor"), 1, &fogColor[0]);
    glUniform1f(loc("fogStart"), fogStart);
    glUniform1f(loc("fogEnd"), fogEnd);
    glUniform1f(loc("mistDensity"), mistDensity);
    glUniform1f(loc("mistFalloff"), mistFalloff);
    glUniform1i(loc("mirrorTex"), 3);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // 2. Depth-aware blur of the raw shadow term (reuses the SSAO blur shader)
    glBindFramebuffer(GL_FRAMEBUFFER, blurFbo_);
    glUseProgram(blurProg_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, rawShadowTex_);
    glUniform1i(glGetUniformLocation(blurProg_, "aoTex"), 0);
    glUniform2f(glGetUniformLocation(blurProg_, "texel"), 1.0f / width_, 1.0f / height_);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
}

void RayTracePass::beginMirror()
{
    glBindFramebuffer(GL_FRAMEBUFFER, mirrorFbo_);
    glViewport(0, 0, width_, height_);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f); // alpha 0 = nothing drawn here
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(0.72f, 0.80f, 0.86f, 1.0f); // back to the scene's clear colour
}

void RayTracePass::endMirror()
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void RayTracePass::cleanup()
{
    destroyTargets();
    if (primTex_)
        glDeleteTextures(1, &primTex_);
    if (cellTex_)
        glDeleteTextures(1, &cellTex_);
    if (vao_)
        glDeleteVertexArrays(1, &vao_);
    if (traceProg_)
        glDeleteProgram(traceProg_);
    if (blurProg_)
        glDeleteProgram(blurProg_);
    primTex_ = cellTex_ = vao_ = traceProg_ = blurProg_ = 0;
}
