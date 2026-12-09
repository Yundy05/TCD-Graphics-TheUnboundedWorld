#include "render/ShadowMap.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <iostream>

bool ShadowMap::init(int size)
{
    size_ = size;

    glGenTextures(1, &depthTex_);
    glBindTexture(GL_TEXTURE_2D, depthTex_);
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

    glGenFramebuffers(1, &fbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTex_, 0);
    glDrawBuffer(GL_NONE); // depth only
    glReadBuffer(GL_NONE);

    const bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);

    if (!ok)
        std::cerr << "ShadowMap: framebuffer is not complete." << std::endl;
    return ok;
}

void ShadowMap::update(const glm::vec3 &focus, const glm::vec3 &sunDirection, float radius)
{
    const glm::vec3 d = glm::normalize(sunDirection); // direction the light travels
    const glm::vec3 up(0.0f, 1.0f, 0.0f);

    // Snap the box centre to whole shadow-map texels (in light space) to stop shimmering
    const glm::mat4 rot = glm::lookAt(glm::vec3(0.0f), d, up);
    glm::vec3 c = glm::vec3(rot * glm::vec4(focus, 1.0f));
    const float texel = 2.0f * radius / static_cast<float>(size_);
    c.x = std::floor(c.x / texel) * texel;
    c.y = std::floor(c.y / texel) * texel;
    const glm::vec3 snapped = glm::vec3(glm::inverse(rot) * glm::vec4(c, 1.0f));

    // Sit the "sun camera" far enough back that tall objects (mountains) are inside the box
    const float dist = radius + 800.0f;
    const glm::mat4 view = glm::lookAt(snapped - d * dist, snapped, up);
    const glm::mat4 proj = glm::ortho(-radius, radius, -radius, radius, 1.0f, dist + radius + 200.0f);
    lightVP_ = proj * view;
}

void ShadowMap::begin()
{
    glGetIntegerv(GL_VIEWPORT, prevViewport_);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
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
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, depthTex_);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(glGetUniformLocation(program, "shadowMap"), unit);
    glUniformMatrix4fv(glGetUniformLocation(program, "lightVP"), 1, GL_FALSE, &lightVP_[0][0]);
    glUniform1f(glGetUniformLocation(program, "shadowTexel"), 1.0f / static_cast<float>(size_));
}

void ShadowMap::cleanup()
{
    if (depthTex_)
        glDeleteTextures(1, &depthTex_);
    if (fbo_)
        glDeleteFramebuffers(1, &fbo_);
    depthTex_ = fbo_ = 0;
}
