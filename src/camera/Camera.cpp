#include "camera/Camera.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

glm::vec3 Camera::forward() const {
    const float yaw = glm::radians(yawDeg);
    const float pitch = glm::radians(pitchDeg);
    return glm::normalize(glm::vec3(std::cos(pitch) * std::cos(yaw),
                                    std::sin(pitch),
                                    std::cos(pitch) * std::sin(yaw)));
}

glm::mat4 Camera::view() const {
    return glm::lookAt(position, position + forward(), glm::vec3(0.0f, 1.0f, 0.0f));
}

void Camera::update(GLFWwindow* window, float dt) {
    auto down = [&](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };

    if (down(GLFW_KEY_LEFT)) yawDeg -= turnSpeed * dt;
    if (down(GLFW_KEY_RIGHT)) yawDeg += turnSpeed * dt;
    if (down(GLFW_KEY_I)) pitchDeg += turnSpeed * dt;
    if (down(GLFW_KEY_K)) pitchDeg -= turnSpeed * dt;
    pitchDeg = std::clamp(pitchDeg, -89.0f, 89.0f);

    const glm::vec3 fwd = forward();
    const glm::vec3 right = glm::normalize(glm::cross(fwd, glm::vec3(0.0f, 1.0f, 0.0f)));
    const float step = moveSpeed * dt;

    if (down(GLFW_KEY_W) || down(GLFW_KEY_UP)) position += fwd * step;
    if (down(GLFW_KEY_S) || down(GLFW_KEY_DOWN)) position -= fwd * step;
    if (down(GLFW_KEY_D)) position += right * step;
    if (down(GLFW_KEY_A)) position -= right * step;
    if (down(GLFW_KEY_E)) position.y += step;
    if (down(GLFW_KEY_Q)) position.y -= step;
}
