#pragma once
#include <glm/glm.hpp>

struct GLFWwindow;

// Free-fly camera. Meets the guideline minimum: forward/back and turn left/right.
//   W / Up     forward        S / Down   backward
//   A / D      strafe         Q / E      down / up
//   Left/Right turn           I / K      look up / down
class Camera {
public:
    glm::vec3 position{0.0f, 60.0f, 300.0f};
    float yawDeg = -90.0f;   // -90 looks down -Z
    float pitchDeg = -8.0f;
    float moveSpeed = 120.0f;  // world units per second
    float turnSpeed = 60.0f;   // degrees per second

    void update(GLFWwindow* window, float dt);
    glm::vec3 forward() const;
    glm::mat4 view() const;
};
