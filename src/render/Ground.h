#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>

#include <string>
#include <limits>

class ShadowMap;

// An endless-looking ground plane: one large quad that follows the camera in
// whole-tile steps, with a world-space checker pattern and distance fog.
class Ground
{
public:
    bool init(const std::string &vertPath, const std::string &fragPath);
    void render(const glm::mat4 &viewProj, const glm::vec3 &cameraPos);
    void cleanup();
    const ShadowMap *shadow = nullptr;

    float tileSize = 50.0f;
    float halfSize = 2800.0f; // keep below the camera far plane (3000)
    float fogStart = 800.0f;
    float fogEnd = 2400.0f;
    glm::vec3 fogColor{0.72f, 0.80f, 0.86f}; // must match glClearColor in main.cpp
    glm::vec3 sunDirection{-0.5f, -0.4f, -0.5f};
    GLuint texture = 0;

private:
    GLuint program_ = 0;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;

    GLint vpLoc_ = -1;
    GLint centreLoc_ = -1;
    GLint halfSizeLoc_ = -1;
    GLint cameraPosLoc_ = -1;
    GLint fogColorLoc_ = -1;
    GLint tileSizeLoc_ = -1;
    GLint fogStartLoc_ = -1;
    GLint fogEndLoc_ = -1;
    GLint sunLoc_ = -1;
    GLint texLoc_ = -1;

    void rebuildTerrain(float centreX, float centreZ);

    GLsizei terrainIndexCount_ = 0;
    int terrainCellX_ = std::numeric_limits<int>::max();
    int terrainCellZ_ = std::numeric_limits<int>::max();
};
