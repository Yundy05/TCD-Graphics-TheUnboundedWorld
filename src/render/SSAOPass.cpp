#include "render/SSAOPass.h"

#include <algorithm>
#include <iostream>

#include "render/shader.h"

bool SSAOPass::init(const std::string &shaderDir, int width, int height)
{
    const std::string vert = shaderDir + "/fullscreen.vert";
    ssaoProg_ = LoadShadersFromFile(vert.c_str(), (shaderDir + "/ssao.frag").c_str());
    blurProg_ = LoadShadersFromFile(vert.c_str(), (shaderDir + "/ssao_blur.frag").c_str());
    if (!ssaoProg_ || !blurProg_)
    {
        std::cerr << "SSAOPass: failed to load shaders." << std::endl;
        return false;
    }
    glGenVertexArrays(1, &vao_);
    width_ = std::max(1, width);
    height_ = std::max(1, height);
    createTargets();
    return true;
}

void SSAOPass::createTargets()
{
    halfW_ = width_; // full resolution (the names are kept from the half-res version)
    halfH_ = height_;

    glGenFramebuffers(2, fbo_);
    glGenTextures(2, tex_);
    for (int i = 0; i < 2; ++i)
    {
        glBindTexture(GL_TEXTURE_2D, tex_[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RG16F, halfW_, halfH_, 0, GL_RG, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glBindFramebuffer(GL_FRAMEBUFFER, fbo_[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex_[i], 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
            std::cerr << "SSAOPass: framebuffer is not complete." << std::endl;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void SSAOPass::destroyTargets()
{
    if (fbo_[0])
        glDeleteFramebuffers(2, fbo_);
    if (tex_[0])
        glDeleteTextures(2, tex_);
    fbo_[0] = fbo_[1] = tex_[0] = tex_[1] = 0;
}

void SSAOPass::resize(int width, int height)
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

void SSAOPass::compute(GLuint depthTexture, const glm::mat4 &proj)
{
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glBindVertexArray(vao_);

    // 1. Occlusion estimate: depth -> half-res target 0
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_[0]);
    glViewport(0, 0, halfW_, halfH_);
    glUseProgram(ssaoProg_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, depthTexture);
    glUniform1i(glGetUniformLocation(ssaoProg_, "depthTex"), 0);
    glUniformMatrix4fv(glGetUniformLocation(ssaoProg_, "proj"), 1, GL_FALSE, &proj[0][0]);
    glUniform4f(glGetUniformLocation(ssaoProg_, "projInfo"), proj[0][0], proj[1][1], proj[2][2], proj[3][2]);
    glUniform2f(glGetUniformLocation(ssaoProg_, "texel"), 1.0f / width_, 1.0f / height_);
    glUniform1f(glGetUniformLocation(ssaoProg_, "radius"), radius);
    glUniform1f(glGetUniformLocation(ssaoProg_, "bias"), bias);
    glUniform1f(glGetUniformLocation(ssaoProg_, "power"), power);
    glUniform1f(glGetUniformLocation(ssaoProg_, "fadeStart"), fadeStart);
    glUniform1f(glGetUniformLocation(ssaoProg_, "fadeEnd"), fadeEnd);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // 2. Depth-aware blur: target 0 -> target 1
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_[1]);
    glUseProgram(blurProg_);
    glBindTexture(GL_TEXTURE_2D, tex_[0]);
    glUniform1i(glGetUniformLocation(blurProg_, "aoTex"), 0);
    glUniform2f(glGetUniformLocation(blurProg_, "texel"), 1.0f / halfW_, 1.0f / halfH_);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindVertexArray(0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
}

void SSAOPass::cleanup()
{
    destroyTargets();
    if (vao_)
        glDeleteVertexArrays(1, &vao_);
    if (ssaoProg_)
        glDeleteProgram(ssaoProg_);
    if (blurProg_)
        glDeleteProgram(blurProg_);
    vao_ = ssaoProg_ = blurProg_ = 0;
}
