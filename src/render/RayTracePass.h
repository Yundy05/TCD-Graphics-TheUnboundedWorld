#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>

#include <string>
#include <vector>

#include "world/ChunkManager.h"

// Ray-traced soft shadows and mirror pools. Props are flattened into cones and boxes,
// binned into a uniform grid, and traced in a fragment shader from the scene's depth texture.
class RayTracePass
{
public:
    bool init(const std::string &shaderDir, int width, int height);
    void resize(int width, int height);
    void updateScene(const std::vector<Prop> &props, const glm::vec3 &centre);
    void compute(GLuint depthTexture, const glm::mat4 &invViewProj, const glm::vec3 &cameraPos,
                 const glm::vec3 &sunTravelDirection, const glm::vec3 &botFeet, float botHeight, float time);
    GLuint shadowTexture() const { return blurTex_; }
    GLuint poolTexture() const { return poolTex_; }
    void cleanup();

    bool enabled = true;
    float sunAngularRadius = 0.05f; // radians: bigger = softer, wider penumbra
    float shadowStrength = 0.6f;    // how dark a full shadow is
    glm::vec3 fogColor{0.72f, 0.80f, 0.86f};
    float fogStart = 500.0f;
    float fogEnd = 1500.0f;
    float mistDensity = 0.0f; // set from main each frame
    float mistFalloff = 0.01f;
    void beginMirror(); // start drawing the mirrored bot into its own buffer
    void endMirror();

private:
    void createTargets();
    void destroyTargets();

    int width_ = 0, height_ = 0;
    GLuint rtFbo_ = 0, poolTex_ = 0, rawShadowTex_ = 0;
    GLuint blurFbo_ = 0, blurTex_ = 0;
    GLuint primTex_ = 0, cellTex_ = 0;
    GLuint vao_ = 0;
    GLuint traceProg_ = 0, blurProg_ = 0;

    bool built_ = false;
    glm::vec2 origin_{0.0f};
    size_t propCount_ = 0;
    GLuint mirrorFbo_ = 0, mirrorTex_ = 0, mirrorDepth_ = 0;
};
