#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>

#include <string>

// Screen-space ambient occlusion computed from the scene's depth texture
class SSAOPass
{
public:
    bool init(const std::string &shaderDir, int width, int height);
    void resize(int width, int height);
    void compute(GLuint depthTexture, const glm::mat4 &proj);
    GLuint aoTexture() const { return tex_[1]; }
    void cleanup();

    bool enabled = true;
    bool showAO = false; // debug: display only the occlusion
    float strength = 1.0f;
    float radius = 9.0f;      // world units: how far from a surface occluders count
    float bias = 1.0f;        // avoids a surface shadowing itself
    float power = 1.5f;       // contrast of the darkening
    float fadeStart = 500.0f; // occlusion fades out between these distances
    float fadeEnd = 1000.0f;

private:
    void createTargets();
    void destroyTargets();

    int width_ = 0, height_ = 0, halfW_ = 0, halfH_ = 0;
    GLuint fbo_[2] = {0, 0};
    GLuint tex_[2] = {0, 0};
    GLuint vao_ = 0;
    GLuint ssaoProg_ = 0, blurProg_ = 0;
};
