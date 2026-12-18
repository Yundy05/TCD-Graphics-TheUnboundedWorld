#include "render/ShadowMap.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <iostream>

namespace
{
    // Sun-camera matrix for one cascade, with the box snapped to whole texels to stop shimmering
    glm::mat4 buildLightVP(const glm::vec3 &focus, const glm::vec3 &d, float radius, int size)
    {
        const glm::vec3 up(0.0f, 1.0f, 0.0f);

        const glm::mat4 rot = glm::lookAt(glm::vec3(0.0f), d, up);
        glm::vec3 c = glm::vec3(rot * glm::vec4(focus, 1.0f));
        const float texel = 2.0f * radius / static_cast<float>(size);
        c.x = std::floor(c.x / texel) * texel;
        c.y = std::floor(c.y / texel) * texel;
        const glm::vec3 snapped = glm::vec3(glm::inverse(rot) * glm::vec4(c, 1.0f));

        // Sit the "sun camera" far enough back that tall objects (mountains) are inside the box
        const float dist = radius + 800.0f;
        const glm::mat4 view = glm::lookAt(snapped - d * dist, snapped, up);
        const glm::mat4 proj = glm::ortho(-radius, radius, -radius, radius, 1.0f, dist + radius + 200.0f);
        return proj * view;
    }
} // namespace

bool ShadowMap::init(int size)
{
    size_ = size;
    bool ok = true;

    for (int c = 0; c < kCascades; ++c)
    {
        glGenTextures(1, &depthTex_[c]);
        glBindTexture(GL_TEXTURE_2D, depthTex_[c]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0,
                     GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); // hardware 2x2 PCF
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        const float border[4] = {1.0f, 1.0f, 1.0f, 1.0f}; // outside the map = lit
        glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);

        glGenFramebuffers(1, &fbo_[c]);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo_[c]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTex_[c], 0);
        glDrawBuffer(GL_NONE); // depth only
        glReadBuffer(GL_NONE);

        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            ok = false;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);

    if (!ok)
        std::cerr << "ShadowMap: framebuffer is not complete." << std::endl;
    return ok;
}

void ShadowMap::update(const glm::vec3 &focus, const glm::vec3 &sunDirection, float nearRadius, float farRadius)
{
    const glm::vec3 d = glm::normalize(sunDirection); // direction the light travels
    radius_[0] = nearRadius;
    radius_[1] = farRadius;
    lightVP_[0] = buildLightVP(focus, d, nearRadius, size_);
    lightVP_[1] = buildLightVP(focus, d, farRadius, size_);
}

void ShadowMap::begin(int cascade)
{
    glGetIntegerv(GL_VIEWPORT, prevViewport_);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_[cascade]);
    glViewport(0, 0, size_, size_);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_POLYGON_OFFSET_FILL); // slope-scaled bias against shadow acne
    glPolygonOffset(2.0f, 4.0f);
}

void ShadowMap::end()
{
    glDisable(GL_POLYGON_OFFSET_FILL);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(prevViewport_[0], prevViewport_[1], prevViewport_[2], prevViewport_[3]);
}

void ShadowMap::apply(GLuint program, int unit) const
{
    for (int c = 0; c < kCascades; ++c)
    {
        glActiveTexture(GL_TEXTURE0 + unit + c);
        glBindTexture(GL_TEXTURE_2D, depthTex_[c]);
    }
    glActiveTexture(GL_TEXTURE0);

    glUniform1i(glGetUniformLocation(program, "shadowMap"), unit);
    glUniform1i(glGetUniformLocation(program, "shadowMapFar"), unit + 1);
    glUniformMatrix4fv(glGetUniformLocation(program, "lightVP"), 1, GL_FALSE, &lightVP_[0][0][0]);
    glUniformMatrix4fv(glGetUniformLocation(program, "lightVPFar"), 1, GL_FALSE, &lightVP_[1][0][0]);
    glUniform1f(glGetUniformLocation(program, "shadowTexel"), 1.0f / static_cast<float>(size_));
    glUniform1f(glGetUniformLocation(program, "shadowWorldTexel"), 2.0f * radius_[0] / static_cast<float>(size_));
    glUniform1f(glGetUniformLocation(program, "shadowWorldTexelFar"), 2.0f * radius_[1] / static_cast<float>(size_));
}

void ShadowMap::cleanup()
{
    for (int c = 0; c < kCascades; ++c)
    {
        if (depthTex_[c])
            glDeleteTextures(1, &depthTex_[c]);
        if (fbo_[c])
            glDeleteFramebuffers(1, &fbo_[c]);
        depthTex_[c] = fbo_[c] = 0;
    }
}
