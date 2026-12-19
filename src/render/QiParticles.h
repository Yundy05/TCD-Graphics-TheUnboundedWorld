#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>

#include <string>

// A field of drifting qi sparkles around the player, drawn as additive glowing points.
class QiParticles
{
public:
    static constexpr int kMax = 14000;
    float boxSize = 3000.0f; // width of the field around the player (main sets this from the fog distance)
    float fogStart = 400.0f; // main sets these to match the scene's fog
    float fogEnd = 1450.0f;

    bool init(const std::string &vertPath, const std::string &fragPath);
    // amount 0..1 scales how many are drawn; pixelScale = viewportHeight / (2 * tan(fov / 2))
    void render(const glm::mat4 &viewProj, const glm::vec3 &cameraPos, const glm::vec3 &centre,
                float time, float nightness, float pixelScale, float amount);
    void cleanup();

private:
    GLuint program_ = 0, vao_ = 0, vbo_ = 0;
};
