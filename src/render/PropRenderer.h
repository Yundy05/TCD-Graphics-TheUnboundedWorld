#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>

#include <string>

#include "render/Mesh.h"

class ShadowMap;

// Draws lit, fogged meshes. Call begin() once per frame, then draw() per object.
class PropRenderer
{
public:
    // Which texture a part uses (Plain = just its colour)
    enum Material
    {
        Plain = 0,
        Bark,
        Bamboo,
        Boulder,
        Pillar,
        Peak,
        Plaster,
        Brick,
        Roof,
        Snow,
        kMaterialCount = 9
    };

    bool init(const std::string &vertPath, const std::string &fragPath);
    bool loadMaterials(const std::string &dir); // loads bark.jpg, bamboo.jpg, ... from dir
    void begin(const glm::mat4 &viewProj, const glm::vec3 &cameraPos);
    void draw(const Mesh &mesh, const glm::mat4 &model, const glm::vec3 &colour, int material = Plain) const;
    void cleanup();
    const ShadowMap *shadow = nullptr;
    bool initDepth(const std::string &vertPath, const std::string &fragPath);
    void beginDepth(const glm::mat4 &lightVP); // draw() now renders depth only
    void endDepth();

    glm::vec3 sunDirection{-0.4f, -1.0f, -0.3f};
    glm::vec3 fogColor{0.72f, 0.80f, 0.86f}; // keep equal to Ground::fogColor and glClearColor
    float fogStart = 500.0f;
    float fogEnd = 1500.0f;

private:
    static constexpr int kFirstUnit = 7; // texture units 7..15 hold the materials (5 and 6 are the shadow maps)

    GLuint program_ = 0;
    GLint vpLoc_ = -1;
    GLint modelLoc_ = -1;
    GLint colourLoc_ = -1;
    GLint materialLoc_ = -1;
    GLint sunLoc_ = -1;
    GLint cameraPosLoc_ = -1;
    GLint fogColorLoc_ = -1;
    GLint fogStartLoc_ = -1;
    GLint fogEndLoc_ = -1;
    GLuint matTex_[kMaterialCount] = {};
    GLuint depthProgram_ = 0;
    GLint depthVpLoc_ = -1;
    GLint depthModelLoc_ = -1;
    bool depthMode_ = false;
};
