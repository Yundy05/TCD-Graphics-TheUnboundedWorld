#pragma once
#include <glm/glm.hpp>
#include <string>

// TODO (Phase 1): port `MyBot` from reference_labs/lab4_character.cpp:
//   glTF loading, VAO/VBO binding, prepareSkinning, updateAnimation, updateSkinning, render.
// Use shaders/character/bot.vert and bot.frag. Do NOT define TINYGLTF_IMPLEMENTATION here:
// it is defined once in src/render/third_party_impl.cpp.
class Character {
public:
    bool load(const std::string& gltfPath);
    void update(float timeSeconds);
    void render(const glm::mat4& viewProjection);
    void cleanup();
};
