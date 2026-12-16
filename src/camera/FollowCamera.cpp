#include "camera/FollowCamera.h"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>

#include "character/Character.h"
#include "world/Terrain.h"
#include "world/WorldCollision.h"

static float g_scroll = 0.0f;

void FollowCamera::scrollCallback(GLFWwindow *, double, double yoffset)
{
    g_scroll += static_cast<float>(yoffset);
}

float FollowCamera::update(GLFWwindow *window, float dt, Character &player, const std::vector<Prop> &props)
{

    dt = glm::clamp(dt, 0.0f, 0.05f);

    if (!groundInit_)
    {
        // Preserve the model's existing vertical offset above the ground.
        // The new terrain is zero at the normal spawn point.
        groundY_ = player.position.y;
        groundInit_ = true;
    }

    // --- Zoom: Q/E keys and mouse wheel ---
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        distance -= zoomSpeed * dt;
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
        distance += zoomSpeed * dt;
    distance -= g_scroll * 15.0f;
    g_scroll = 0.0f;
    distance = glm::clamp(distance, minDistance, maxDistance);

    // Keep the actual airborne world height when moving over hills.
    // Grounded movement below follows the terrain directly.
    const bool wasGrounded = height_ <= 0.0f && vy_ <= 0.0f;

    const float oldGround =
        terrain::height(player.position.x, player.position.z);

    const float previousFeetY = oldGround + height_;

    // --- Jump physics ---
    const bool onGround = (height_ <= 0.0f);
    const bool spaceDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
    if (onGround && spaceDown && !spaceWasDown_) // only on a fresh press
        vy_ = jumpSpeed;
    spaceWasDown_ = spaceDown;

    if (!onGround || vy_ > 0.0f)
    {
        vy_ -= gravity * dt;
        height_ += vy_ * dt;
        if (height_ <= 0.0f)
        {
            height_ = 0.0f;
            vy_ = 0.0f;
        }
    }

    // Tell the character how strongly to show the jump pose, and whether he is rising or falling
    const float target = height_ > 0.0f ? 1.0f : 0.0f;
    jumpBlend_ += glm::clamp(target - jumpBlend_, -12.0f * dt, 12.0f * dt);
    player.jumpWeight = jumpBlend_;
    player.jumpRise = glm::clamp(vy_ / jumpSpeed, -1.0f, 1.0f); // +1 rising, -1 falling

    // --- Camera orbit: arrow keys and click-and-drag ---
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        yaw_ -= turnRate * dt;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        yaw_ += turnRate * dt;

    double mx = 0.0, my = 0.0;
    glfwGetCursorPos(window, &mx, &my);
    const bool mouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    if (mouseDown && dragging_)
    {
        yaw_ += static_cast<float>(mx - lastX_) * mouseSensitivity;
        pitch_ += static_cast<float>(my - lastY_) * mouseSensitivity;
    }
    dragging_ = mouseDown;
    lastX_ = mx;
    lastY_ = my;

    // --- Movement relative to the camera's heading ---
    const glm::vec3 forward(std::sin(yaw_), 0.0f, -std::cos(yaw_));
    const glm::vec3 right(std::cos(yaw_), 0.0f, std::sin(yaw_));

    glm::vec3 dir(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        dir += forward;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        dir -= forward;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        dir += right;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        dir -= right;

    float speed = 0.0f;
    if (glm::length(dir) > 0.001f)
    {
        dir = glm::normalize(dir);
        const bool sprint = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
        speed = walkSpeed * (sprint ? sprintMultiplier : 1.0f);
        const float distanceToMove = speed * dt;
        const int steps = std::max(
            1, static_cast<int>(std::ceil(distanceToMove / 2.0f)));

        const glm::vec3 step = dir * (distanceToMove / steps);

        // A newly started jump already has a positive height_.
        const bool followGround = wasGrounded && height_ <= 0.0f;

        // The jump block has advanced height_ by this frame's vertical motion.
        const float airborneFeetY =
            previousFeetY + (height_ - (previousFeetY - oldGround));

        for (int i = 0; i < steps; ++i)
        {
            player.position += step;

            const float localGround =
                terrain::height(player.position.x, player.position.z);

            const float feetY =
                followGround
                    ? localGround
                    : std::max(localGround, airborneFeetY);

            worldCollision::resolve(
                player.position,
                feetY,
                collisionRadius,
                collisionHeight,
                props);
        }

        // Turn the bot smoothly toward his direction of travel (shortest way round)
        const float targetYaw = std::atan2(dir.x, dir.z);
        float diff = targetYaw - player.yawRadians;
        diff = std::atan2(std::sin(diff), std::cos(diff));
        player.yawRadians += diff * std::min(1.0f, 12.0f * dt);
    }

    const float newGround =
        terrain::height(player.position.x, player.position.z);

    if (wasGrounded && height_ <= 0.0f)
    {
        height_ = 0.0f;
    }
    else
    {
        // Convert the airborne height from the old ground to the new ground.
        const float worldFeetY = oldGround + height_;
        height_ = worldFeetY - newGround;

        if (height_ <= 0.0f)
        {
            height_ = 0.0f;
            vy_ = 0.0f;
        }
    }

    player.position.y = groundY_ + newGround + height_;

    // --- Place the camera behind and above the player ---
    target_ = glm::vec3(
        player.position.x,
        newGround + targetHeight + 0.5f * height_,
        player.position.z);

    const glm::vec3 look(
        std::cos(pitch_) * std::sin(yaw_),
        -std::sin(pitch_),
        -std::cos(pitch_) * std::cos(yaw_));

    position = target_ - look * distance;
    position.y = std::max(
        position.y,
        terrain::height(position.x, position.z) + 8.0f); // stay above the hills

    return speed;
}

glm::mat4 FollowCamera::view() const
{
    return glm::lookAt(position, target_, glm::vec3(0.0f, 1.0f, 0.0f));
}
