#include "camera/Camera.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

glm::vec3 Camera::forward() const
{
    const float yaw = glm::radians(yawDeg);
    const float pitch = glm::radians(pitchDeg);
    return glm::normalize(glm::vec3(std::cos(pitch) * std::cos(yaw),
                                    std::sin(pitch),
                                    std::cos(pitch) * std::sin(yaw)));
}

glm::mat4 Camera::view() const
{
    return glm::lookAt(position, position + forward(), glm::vec3(0.0f, 1.0f, 0.0f));
}

void Camera::update(GLFWwindow *window, float dt)
{
    auto down = [&](int key)
    { return glfwGetKey(window, key) == GLFW_PRESS; };

    // --- Mouse look: hold the left button and drag ---
    double mx = 0.0, my = 0.0;
    glfwGetCursorPos(window, &mx, &my);
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
    {
        if (dragging_)
        {
            yawDeg += static_cast<float>(mx - lastX_) * mouseSensitivity;   // drag right: look right
            pitchDeg -= static_cast<float>(my - lastY_) * mouseSensitivity; // drag up: look up
        }
        dragging_ = true;
        lastX_ = mx;
        lastY_ = my;
    }
    else
    {
        dragging_ = false;
    }

    // --- Keyboard turning (still available) ---
    if (down(GLFW_KEY_LEFT))
        yawDeg -= turnSpeed * dt;
    if (down(GLFW_KEY_RIGHT))
        yawDeg += turnSpeed * dt;
    if (down(GLFW_KEY_I))
        pitchDeg += turnSpeed * dt;
    if (down(GLFW_KEY_K))
        pitchDeg -= turnSpeed * dt;

    pitchDeg = std::clamp(pitchDeg, -89.0f, 89.0f);
    yawDeg = std::fmod(yawDeg, 360.0f); // keep the angle small over long sessions

    // --- Movement ---
    const glm::vec3 fwd = forward();
    const glm::vec3 right = glm::normalize(glm::cross(fwd, glm::vec3(0.0f, 1.0f, 0.0f)));
    float step = moveSpeed * dt;
    if (down(GLFW_KEY_LEFT_SHIFT))
        step *= sprintMultiplier;

    if (down(GLFW_KEY_W) || down(GLFW_KEY_UP))
        position += fwd * step;
    if (down(GLFW_KEY_S) || down(GLFW_KEY_DOWN))
        position -= fwd * step;
    if (down(GLFW_KEY_D))
        position += right * step;
    if (down(GLFW_KEY_A))
        position -= right * step;
    if (down(GLFW_KEY_E))
        position.y += step;
    if (down(GLFW_KEY_Q))
        position.y -= step;
}
