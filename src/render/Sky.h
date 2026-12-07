#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>

#include <string>

// Full-screen gradient sky with a sun. Draw it first each frame, before the ground.
class Sky
{
public:
    bool init(const std::string &vertPath, const std::string &fragPath);
    void render(const glm::mat4 &viewProj, const glm::vec3 &cameraPos);
    void cleanup();

    glm::vec3 sunDirection{-0.5f, -0.4f, -0.5f}; // direction the light travels
    glm::vec3 horizonColor{0.72f, 0.80f, 0.86f}; // keep equal to the fog colour
    glm::vec3 zenithColor{0.30f, 0.50f, 0.82f};

private:
    GLuint program_ = 0;
    GLuint vao_ = 0; // empty VAO: core profile requires one even with no vertex data
    GLint invVPLoc_ = -1;
    GLint cameraPosLoc_ = -1;
    GLint sunLoc_ = -1;
    GLint horizonLoc_ = -1;
    GLint zenithLoc_ = -1;
};
