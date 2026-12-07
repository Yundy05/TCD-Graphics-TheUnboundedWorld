#pragma once
#include <glm/glm.hpp>

struct GLFWwindow;

// Free-fly camera.
//   Left mouse drag   look around (yaw + pitch)
//   W / Up            forward        S / Down   backward
//   A / D             strafe         Q / E      down / up
//   Left / Right      turn           I / K      look up / down
//   Left Shift        move faster
class Camera
{
public:
    glm::vec3 position{0.0f, 60.0f, 300.0f};
    float yawDeg = -90.0f; // -90 looks down -Z
    float pitchDeg = -8.0f;
    float moveSpeed = 120.0f;       // world units per second
    float turnSpeed = 60.0f;        // degrees per second (keyboard turning)
    float mouseSensitivity = 0.15f; // degrees per pixel dragged
    float sprintMultiplier = 4.0f;  // speed boost while Shift is held

    void update(GLFWwindow *window, float dt);
    glm::vec3 forward() const;
    glm::mat4 view() const;

private:
    bool dragging_ = false;
    double lastX_ = 0.0;
    double lastY_ = 0.0;
};
