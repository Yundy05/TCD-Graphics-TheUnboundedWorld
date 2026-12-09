#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>

// Directional-light shadow map (depth texture + FBO) that follows the camera.
class ShadowMap
{
public:
    bool init(int size);
    // Position the sun's orthographic box around `focus` (world space), covering `radius` units.
    void update(const glm::vec3 &focus, const glm::vec3 &sunDirection, float radius);
    void begin(); // bind FBO, clear depth, set viewport
    void end();   // restore framebuffer and viewport
    // Call AFTER glUseProgram(program): binds the map and sets shadowMap/lightVP/shadowTexel.
    void apply(GLuint program, int unit = 5) const;
    void cleanup();

    const glm::mat4 &lightVP() const { return lightVP_; }

private:
    GLuint fbo_ = 0;
    GLuint depthTex_ = 0;
    int size_ = 0;
    glm::mat4 lightVP_{1.0f};
    GLint prevViewport_[4] = {0, 0, 0, 0};
};
