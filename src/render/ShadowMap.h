#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>

// Two directional-light shadow maps (cascades) that follow the player:
// cascade 0 is small and sharp, cascade 1 is wide and covers the distance.
class ShadowMap
{
public:
    static constexpr int kCascades = 2;

    bool init(int size);
    // Position both sun boxes around `focus` (world space)
    void update(const glm::vec3 &focus, const glm::vec3 &sunDirection, float nearRadius, float farRadius);
    void begin(int cascade); // bind that cascade's FBO, clear depth, set viewport
    void end();              // restore framebuffer and viewport
    // Call AFTER glUseProgram(program): binds both maps (units `unit` and `unit + 1`) and sets the uniforms.
    void apply(GLuint program, int unit = 5) const;
    void cleanup();

    const glm::mat4 &lightVP(int cascade = 0) const { return lightVP_[cascade]; }

private:
    GLuint fbo_[kCascades] = {0, 0};
    GLuint depthTex_[kCascades] = {0, 0};
    int size_ = 0;
    glm::mat4 lightVP_[kCascades] = {glm::mat4(1.0f), glm::mat4(1.0f)};
    float radius_[kCascades] = {1.0f, 1.0f};
    GLint prevViewport_[4] = {0, 0, 0, 0};
};
