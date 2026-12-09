#include "render/BloomPass.h"

#include <algorithm>
#include <iostream>

#include "render/shader.h"

static GLuint makeColourTexture(int w, int h)
{
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, w, h, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return tex;
}

bool BloomPass::init(const std::string &shaderDir, int width, int height)
{
    const std::string vert = shaderDir + "/fullscreen.vert";
    brightProg_ = LoadShadersFromFile(vert.c_str(), (shaderDir + "/bright.frag").c_str());
    blurProg_ = LoadShadersFromFile(vert.c_str(), (shaderDir + "/blur.frag").c_str());
    compositeProg_ = LoadShadersFromFile(vert.c_str(), (shaderDir + "/composite.frag").c_str());
    if (!brightProg_ || !blurProg_ || !compositeProg_)
    {
        std::cerr << "BloomPass: failed to load shaders." << std::endl;
        return false;
    }

    glGenVertexArrays(1, &vao_); // an empty VAO: the vertex shader generates the triangle itself

    width_ = std::max(1, width);
    height_ = std::max(1, height);
    createTargets();
    return true;
}

void BloomPass::createTargets()
{
    halfW_ = std::max(1, width_ / 2);
    halfH_ = std::max(1, height_ / 2);

    // Full-resolution HDR scene buffer with a depth texture
    sceneTex_ = makeColourTexture(width_, height_);
    glGenTextures(1, &depthTex_);
    glBindTexture(GL_TEXTURE_2D, depthTex_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width_, height_, 0,
                 GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glGenFramebuffers(1, &sceneFbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneTex_, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTex_, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "BloomPass: scene framebuffer is not complete." << std::endl;

    // Two half-resolution targets for the ping-pong blur
    glGenFramebuffers(2, fbo_);
    for (int i = 0; i < 2; ++i)
    {
        tex_[i] = makeColourTexture(halfW_, halfH_);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo_[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex_[i], 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            std::cerr << "BloomPass: blur framebuffer is not complete." << std::endl;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void BloomPass::destroyTargets()
{
    if (sceneFbo_)
        glDeleteFramebuffers(1, &sceneFbo_);
    if (fbo_[0])
        glDeleteFramebuffers(2, fbo_);
    if (sceneTex_)
        glDeleteTextures(1, &sceneTex_);
    if (depthTex_)
        glDeleteTextures(1, &depthTex_);
    if (tex_[0])
        glDeleteTextures(2, tex_);
    sceneFbo_ = sceneTex_ = depthTex_ = 0;
    fbo_[0] = fbo_[1] = tex_[0] = tex_[1] = 0;
}

void BloomPass::resize(int width, int height)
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

void BloomPass::beginScene()
{
    glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo_);
    glViewport(0, 0, width_, height_);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void BloomPass::endScene(GLuint aoTexture, float aoStrength, bool showAO)
{
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glBindVertexArray(vao_);

    // 1. Bright pass: full-res scene -> half-res target 0
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_[0]);
    glViewport(0, 0, halfW_, halfH_);
    glUseProgram(brightProg_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneTex_);
    glUniform1i(glGetUniformLocation(brightProg_, "scene"), 0);
    glUniform2f(glGetUniformLocation(brightProg_, "texel"), 1.0f / width_, 1.0f / height_);
    glUniform1f(glGetUniformLocation(brightProg_, "threshold"), threshold);
    glUniform1f(glGetUniformLocation(brightProg_, "knee"), knee);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // 2. Blur: horizontal 0 -> 1, vertical 1 -> 0, repeated
    glUseProgram(blurProg_);
    glUniform1i(glGetUniformLocation(blurProg_, "image"), 0);
    const GLint dirLoc = glGetUniformLocation(blurProg_, "direction");
    for (int i = 0; i < iterations; ++i)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo_[1]);
        glBindTexture(GL_TEXTURE_2D, tex_[0]);
        glUniform2f(dirLoc, 1.0f / halfW_, 0.0f);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glBindFramebuffer(GL_FRAMEBUFFER, fbo_[0]);
        glBindTexture(GL_TEXTURE_2D, tex_[1]);
        glUniform2f(dirLoc, 0.0f, 1.0f / halfH_);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }

    // 3. Composite scene + glow to the screen
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width_, height_);
    glUseProgram(compositeProg_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneTex_);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, tex_[0]);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, aoTexture);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, rtShadowTex);
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D, rtPoolTex);
    glUniform1i(glGetUniformLocation(compositeProg_, "scene"), 0);
    glUniform1i(glGetUniformLocation(compositeProg_, "bloom"), 1);
    glUniform1i(glGetUniformLocation(compositeProg_, "ao"), 2);
    glUniform1i(glGetUniformLocation(compositeProg_, "rtShadow"), 3);
    glUniform1i(glGetUniformLocation(compositeProg_, "rtPool"), 4);
    glUniform1f(glGetUniformLocation(compositeProg_, "strength"), enabled ? strength : 0.0f);
    glUniform1f(glGetUniformLocation(compositeProg_, "aoStrength"), aoStrength);
    glUniform1f(glGetUniformLocation(compositeProg_, "showAO"), showAO ? 1.0f : 0.0f);
    glUniform1f(glGetUniformLocation(compositeProg_, "rtOn"), rtOn ? 1.0f : 0.0f);
    glUniform1f(glGetUniformLocation(compositeProg_, "rtShadowStrength"), rtShadowStrength);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // Restore state for the next frame
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
}

void BloomPass::cleanup()
{
    destroyTargets();
    if (vao_)
        glDeleteVertexArrays(1, &vao_);
    if (brightProg_)
        glDeleteProgram(brightProg_);
    if (blurProg_)
        glDeleteProgram(blurProg_);
    if (compositeProg_)
        glDeleteProgram(compositeProg_);
    vao_ = brightProg_ = blurProg_ = compositeProg_ = 0;
}
