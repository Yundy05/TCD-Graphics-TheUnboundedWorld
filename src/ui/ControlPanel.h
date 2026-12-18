
#pragma once
#include <cstddef>

struct GLFWwindow;
class BloomPass;
class SSAOPass;
class RayTracePass;

// Pop-up settings window (Dear ImGui). Tab shows or hides it.
class ControlPanel
{
public:
    bool init(GLFWwindow *window);
    void beginFrame(); // first thing each frame
    void draw(BloomPass &bloom, SSAOPass &ssao, RayTracePass &rt, size_t chunks, size_t props);
    void render(); // last thing before swapping buffers
    void cleanup();

    bool wantsMouse() const; // true while the cursor is over the panel

    bool visible = false;
};
