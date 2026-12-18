#pragma once
#include <glm/glm.hpp>
#include <vector>
#include "world/ChunkManager.h"

struct GLFWwindow;
class Character;

// Third-person camera: reads the keyboard/mouse, moves the player, and orbits behind them.
class FollowCamera
{
public:
    glm::vec3 position{0.0f, 80.0f, 0.0f}; // same name the rest of main.cpp already uses

    float walkSpeed = 60.0f; // world units per second
    float sprintMultiplier = 2.5f;
    float distance = 220.0f;    // camera distance from the player
    float targetHeight = 55.0f; // height (world Y) the camera looks at
    float mouseSensitivity = 0.005f;
    float turnRate = 1.8f; // radians per second for the arrow keys

    // Returns the player's speed this frame (world units/second); 0 when standing still.
    float update(
        GLFWwindow *window,
        float dt,
        Character &player,
        const std::vector<Prop> &props);
    glm::mat4 view() const;

    float jumpSpeed = 320.0f; // initial upward speed (world units/second)
    float gravity = 1100.0f;
    float zoomSpeed = 150.0f; // Q/E zoom rate
    float minDistance = 80.0f;
    float maxDistance = 600.0f;
    float collisionRadius = 7.0f;
    float collisionHeight = 68.0f;
    float flySpeedMultiplier = 2.2f; // horizontal speed while flying (Shift still sprints on top)
    float flyClimbSpeed = 220.0f;    // up/down speed while flying
    float maxFlyHeight = 1200.0f;    // ceiling above the ground
    float flyPoseRise = 0.0f;        // jump-pose blend used while flying: 1 = knees tucked, -1 = legs stretched
    double doubleTapWindow = 0.30;   // seconds between Space taps that count as a double tap
    bool isFlying() const { return flying_; }
    bool uiWantsMouse = false; // set by main while the cursor is over the panel

    static void scrollCallback(GLFWwindow *window, double xoffset, double yoffset);

private:
    float yaw_ = 3.14159265f; // looking toward +Z, the way the bot faces at start
    float pitch_ = 0.30f;     // radians above the horizon
    glm::vec3 target_{0.0f};
    bool dragging_ = false;
    double lastX_ = 0.0, lastY_ = 0.0;
    bool groundInit_ = false;
    float groundY_ = 0.0f;
    float height_ = 0.0f;    // height above the ground while jumping
    float vy_ = 0.0f;        // vertical velocity
    float jumpBlend_ = 0.0f; // 0 = on the ground, 1 = full jump pose
    bool spaceWasDown_ = false;
    bool flying_ = false;
    bool fWasDown_ = false;
    double lastSpaceTap_ = -10.0;
    float heightFollow_ = 0.5f; // how much of his altitude the camera tracks (0.5 jumping, 1 flying)
};
