#pragma once
#include <glm/glm.hpp>

#include <memory>
#include <string>

class ShadowMap;
class PropRenderer;

// Skinned, animated glTF character (ported from Lab 4).
class Character
{
public:
    Character();
    ~Character();

    bool load(const std::string &gltfPath, const std::string &vertPath, const std::string &fragPath);
    void update(float animationTime, float dt, bool moving);
    void render(const glm::mat4 &viewProj, const glm::vec3 &cameraPos);
    void cleanup();
    void renderAccessories(const PropRenderer &props) const;

    // Placement in the world
    glm::vec3 position{0.0f, -16.41f, 120.0f};
    float yawRadians = 0.0f; // rotation around the Y axis
    float uniformScale = 0.5f;
    bool inPlace = true; // remove the clip's root motion (run on the spot)

    // Look (match the world's lighting)
    glm::vec3 colour{0.80f, 0.78f, 0.72f};
    glm::vec3 sunDirection{-0.5f, -0.4f, -0.5f};
    glm::vec3 fogColor{0.72f, 0.80f, 0.86f};
    float fogStart = 500.0f;
    float fogEnd = 1500.0f;

    bool loadDepthShader(const std::string &vertPath, const std::string &fragPath);
    void renderDepth(const glm::mat4 &lightVP);
    const ShadowMap *shadow = nullptr;
    float jumpWeight = 0.0f; // 0..1: how much of the jump pose to show (set by FollowCamera)
    float jumpRise = 0.0f;   // +1 rising ... -1 falling

    bool mirrored = false; // draw upside-down about mirrorPlaneY (used for pool reflections)
    float mirrorPlaneY = 0.0f;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    bool loaded_ = false;
};
