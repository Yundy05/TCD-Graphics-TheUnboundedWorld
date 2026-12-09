#pragma once
#include <glad/gl.h>

#include <string>

// Renders the scene into an HDR framebuffer, then adds a blurred glow of its bright areas.
class BloomPass
{
public:
    bool init(const std::string &shaderDir, int width, int height);
    void resize(int width, int height);                                     // cheap: does nothing unless the size changed
    void beginScene();                                                      // draw the scene into the HDR buffer
    void endScene(GLuint aoTexture, float aoStrength, bool showAO = false); // bloom + composite to the screen
    void cleanup();

    GLuint sceneDepthTexture() const { return depthTex_; } // for SSAO later

    bool enabled = true;
    float threshold = 1.1f; // brightness above which pixels start to glow
    float knee = 0.3f;
    float strength = 0.9f;
    int iterations = 3; // blur passes: more = wider glow

    // Ray-traced inputs, set by main each frame
    bool rtOn = false;
    GLuint rtShadowTex = 0;
    GLuint rtPoolTex = 0;
    float rtShadowStrength = 0.6f;

private:
    void createTargets();
    void destroyTargets();

    int width_ = 0, height_ = 0, halfW_ = 0, halfH_ = 0;
    GLuint sceneFbo_ = 0, sceneTex_ = 0, depthTex_ = 0;
    GLuint fbo_[2] = {0, 0};
    GLuint tex_[2] = {0, 0};
    GLuint vao_ = 0;
    GLuint brightProg_ = 0, blurProg_ = 0, compositeProg_ = 0;
};
