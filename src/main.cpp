// Boundless Dao - CSU4405 final project (Tracing the Unbounded World)
#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iomanip>
#include <iostream>
#include <sstream>
#include <cmath>
#include <vector>
#include <algorithm>

#include "app/Config.h"
#include "camera/Camera.h"
#include "camera/FollowCamera.h"
#include "world/ChunkManager.h"

#include "render/Ground.h"
#include "render/Mesh.h"
#include "render/PropRenderer.h"
#include "world/WorldRenderer.h"
#include "render/Sky.h"
#include "character/Character.h"
#include "render/ShadowMap.h"
#include "render/Texture.h"
#include "render/BloomPass.h"
#include "render/SSAOPass.h"
#include "render/RayTracePass.h"
#include "ui/ControlPanel.h"
#include "render/Atmosphere.h"
#include "render/QiParticles.h"

static void keyCallback(GLFWwindow *window, int key, int, int action, int)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GL_TRUE);
}

int main()
{
    if (!glfwInit())
    {
        std::cerr << "Failed to initialise GLFW." << std::endl;
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // macOS
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(config::kWindowWidth, config::kWindowHeight,
                                          "Boundless Dao", nullptr, nullptr);
    if (!window)
    {
        std::cerr << "Failed to open a GLFW window." << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetScrollCallback(window, FollowCamera::scrollCallback);

    if (gladLoadGL(glfwGetProcAddress) == 0)
    {
        std::cerr << "Failed to initialise OpenGL context." << std::endl;
        return -1;
    }

    ControlPanel panel;
    if (!panel.init(window))
    {
        std::cerr << "Failed to initialise the control panel." << std::endl;
        glfwTerminate();
        return -1;
    }
    bool tabWasDown = false;

    glClearColor(0.72f, 0.80f, 0.86f, 1.0f); // pale morning-sky placeholder
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    FollowCamera camera;

    Ground ground;
    if (!ground.init(std::string(DAO_SHADER_DIR) + "/world/ground.vert",
                     std::string(DAO_SHADER_DIR) + "/world/ground.frag"))
    {
        glfwTerminate();
        return -1;
    }

    const GLuint grassTexture = loadTexture2D(std::string(DAO_ASSET_DIR) + "/textures/ground_grass.jpg");
    if (!grassTexture)
    {
        glfwTerminate();
        return -1;
    }
    ground.texture = grassTexture;

    PropRenderer props;
    if (!props.init(std::string(DAO_SHADER_DIR) + "/world/prop.vert",
                    std::string(DAO_SHADER_DIR) + "/world/prop.frag"))
    {
        glfwTerminate();
        return -1;
    }

    if (!props.loadMaterials(std::string(DAO_ASSET_DIR) + "/textures/props"))
        std::cerr << "Some prop textures failed to load; those parts will look black." << std::endl;

    WorldRenderer worldRenderer;
    worldRenderer.init();

    Sky sky;
    if (!sky.init(std::string(DAO_SHADER_DIR) + "/world/sky.vert",
                  std::string(DAO_SHADER_DIR) + "/world/sky.frag"))
    {
        glfwTerminate();
        return -1;
    }

    QiParticles qi;
    if (!qi.init(std::string(DAO_SHADER_DIR) + "/world/qi.vert",
                 std::string(DAO_SHADER_DIR) + "/world/qi.frag"))
    {
        glfwTerminate();
        return -1;
    }

    const glm::vec3 sunDirection = glm::normalize(glm::vec3(-0.5f, -0.4f, -0.5f));
    props.sunDirection = sunDirection;
    ground.sunDirection = sunDirection;
    sky.sunDirection = sunDirection;

    Character bot;
    bot.sunDirection = sunDirection;
    if (!bot.load(
            std::string(DAO_ASSET_DIR) + "/models/bot/bot.gltf",
            std::string(DAO_SHADER_DIR) + "/character/char.vert",
            std::string(DAO_SHADER_DIR) + "/character/char.frag"))
    {
        std::cerr << "Character failed to load; continuing without it." << std::endl;
    }

    ShadowMap shadow;
    if (!shadow.init(4096))
    {
        glfwTerminate();
        return -1;
    }
    ground.shadow = &shadow;
    props.shadow = &shadow;
    bot.shadow = &shadow;
    bot.loadDepthShader(std::string(DAO_SHADER_DIR) + "/shadow/char_depth.vert",
                        std::string(DAO_SHADER_DIR) + "/shadow/depth.frag");

    const bool propShadows = props.initDepth(std::string(DAO_SHADER_DIR) + "/shadow/prop_depth.vert",
                                             std::string(DAO_SHADER_DIR) + "/shadow/depth.frag");

    BloomPass bloom;
    {
        int w = 0, h = 0;
        glfwGetFramebufferSize(window, &w, &h);
        if (!bloom.init(std::string(DAO_SHADER_DIR) + "/post", w, h))
        {
            glfwTerminate();
            return -1;
        }
    }
    bool bWasDown = false;

    SSAOPass ssao;
    {
        int w = 0, h = 0;
        glfwGetFramebufferSize(window, &w, &h);
        if (!ssao.init(std::string(DAO_SHADER_DIR) + "/post", w, h))
        {
            glfwTerminate();
            return -1;
        }
    }

    RayTracePass rt;
    rt.enabled = true; // start with ray tracing on

    {
        int w = 0, h = 0;
        glfwGetFramebufferSize(window, &w, &h);
        if (!rt.init(std::string(DAO_SHADER_DIR) + "/post", w, h))
        {
            glfwTerminate();
            return -1;
        }
    }

    const float chunkSize = 400.0f;
    const int loadRadius = 5;
    ChunkManager world(chunkSize, loadRadius);

    // Fog must be fully opaque before the edge of the loaded world, or chunks visibly pop in.
    // Worst case: the nearest unloaded chunk, with the player standing in the corner of his own chunk.
    float safeDistance = 1e9f;
    for (int dz = -loadRadius - 1; dz <= loadRadius + 1; ++dz)
        for (int dx = -loadRadius - 1; dx <= loadRadius + 1; ++dx)
            if (dx * dx + dz * dz > loadRadius * loadRadius)
            {
                const float nx = static_cast<float>(std::max(std::abs(dx) - 1, 0));
                const float nz = static_cast<float>(std::max(std::abs(dz) - 1, 0));
                safeDistance = std::min(safeDistance, std::sqrt(nx * nx + nz * nz) * chunkSize);
            }
    const float fogEndDist = safeDistance - 150.0f; // radius 4 -> about 980, radius 5 -> about 1450
    const float fogStartDist = fogEndDist * 0.3f;
    ground.fogStart = fogStartDist;
    ground.fogEnd = fogEndDist;
    props.fogStart = fogStartDist;
    props.fogEnd = fogEndDist;
    rt.fogStart = fogStartDist;
    rt.fogEnd = fogEndDist;
    qi.boxSize = fogEndDist * 2.2f; // wide enough that the field reaches past where the fog hides everything
    qi.fogStart = fogStartDist;
    qi.fogEnd = fogEndDist;

    bool oWasDown = false, vWasDown = false;

    double lastTime = glfwGetTime();
    double fpsTimer = 0.0;
    unsigned long frames = 0;

    float animTime = 0.0f;

    std::vector<Prop> nearProps, farProps;

    while (!glfwWindowShouldClose(window))
    {
        const double now = glfwGetTime();
        const float dt = static_cast<float>(now - lastTime);
        lastTime = now;

        panel.beginFrame();
        const bool tabDown = glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS;
        if (tabDown && !tabWasDown)
            panel.visible = !panel.visible;
        tabWasDown = tabDown;
        camera.uiWantsMouse = panel.wantsMouse();

        atmosphere().update(dt);
        const Atmosphere &atmo = atmosphere();
        const glm::vec3 keyDirection = atmo.lightTravel; // sun by day, moon by night
        rt.fogColor = atmo.fogColor;
        rt.mistDensity = atmo.mistEnabled ? atmo.mistDensity : 0.0f;
        rt.mistFalloff = atmo.mistFalloff;

        // Load collision props around the player before moving.
        world.update(bot.position);

        const float moveSpeed = camera.update(window, dt, bot, world.activeProps());

        // Refresh again if movement crossed a chunk boundary.
        world.update(bot.position);

        // Legs only animate while moving; playback rate scales with speed so feet match the ground
        animTime += dt * 2.0f * (moveSpeed / camera.walkSpeed);
        bot.update(animTime, dt, moveSpeed > 0.01f);
        atmosphere().fogCenter = bot.position;

        // Light from the nearest lanterns (the shaders take up to 8)
        {
            Atmosphere &a = atmosphere();
            float bestD2[Atmosphere::kMaxLights];
            const Prop *bestP[Atmosphere::kMaxLights];
            int found = 0;
            for (const Prop &p : world.activeProps())
            {
                if (p.type != PropType::Lantern)
                    continue;
                const float dx = p.position.x - bot.position.x;
                const float dz = p.position.z - bot.position.z;
                const float d2 = dx * dx + dz * dz;
                if (found < Atmosphere::kMaxLights)
                {
                    bestD2[found] = d2;
                    bestP[found++] = &p;
                    continue;
                }
                int far = 0; // replace the farthest kept lantern if this one is closer
                for (int i = 1; i < found; ++i)
                    if (bestD2[i] > bestD2[far])
                        far = i;
                if (d2 < bestD2[far])
                {
                    bestD2[far] = d2;
                    bestP[far] = &p;
                }
            }
            a.lightCount = found;
            for (int i = 0; i < found; ++i)
            {
                const Prop &p = *bestP[i];
                const float phase = p.position.x * 0.37f + p.position.z * 0.73f;
                const float flicker = 0.88f + 0.12f * std::sin(a.clock * 6.0f + phase) +
                                      0.05f * std::sin(a.clock * 17.0f + phase * 2.0f);
                const float bright = a.lanternGlow * (0.35f + 0.65f * a.nightness) * flicker;
                a.lightPos[i] = glm::vec4(p.position.x, p.position.y + 6.0f * p.scale, p.position.z, bright);
            }
        }

        // Two shadow maps centred on the player: a sharp near map and a wide far map
        const float nearR = atmo.shadowRadius;
        const float farR = std::max(atmo.shadowFarRadius, nearR * 1.5f);
        const glm::vec3 shadowFocus(bot.position.x, 0.0f, bot.position.z);
        shadow.update(shadowFocus, keyDirection, nearR, farR);

        // With ray tracing on, the ray tracer shadows props near the player (its grid reaches about
        // 1600 units), so the maps only take props beyond 1400, where the mist hides the handover.
        const float rtReach = rt.enabled ? 1400.0f : 0.0f;

        // A prop belongs in a map if any part of it can land inside that map's box (light-space test)
        auto insideBox = [](const glm::mat4 &vp, float radius, const Prop &p)
        {
            const glm::vec4 c = vp * glm::vec4(p.position, 1.0f);
            const float limit = 1.0f + (120.0f + 160.0f * p.scale) / radius; // margin = the prop's own size
            return std::abs(c.x / c.w) <= limit && std::abs(c.y / c.w) <= limit;
        };

        nearProps.clear();
        farProps.clear();
        for (const Prop &p : world.activeProps())
        {
            if (rtReach > 0.0f)
            {
                const float dx = p.position.x - bot.position.x;
                const float dz = p.position.z - bot.position.z;
                if (dx * dx + dz * dz < rtReach * rtReach)
                    continue; // the ray tracer shadows this one
            }
            if (insideBox(shadow.lightVP(1), farR, p))
                farProps.push_back(p);
            if (insideBox(shadow.lightVP(0), nearR, p))
                nearProps.push_back(p);
        }

        for (int c = 0; c < ShadowMap::kCascades; ++c)
        {
            shadow.begin(c);
            bot.renderDepth(shadow.lightVP(c));
            if (propShadows)
            {
                props.beginDepth(shadow.lightVP(c));
                worldRenderer.render(props, c == 0 ? nearProps : farProps);
                props.endDepth();
            }
            shadow.end();
        }

        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        bloom.resize(fbW, fbH);
        ssao.resize(fbW, fbH);
        rt.resize(fbW, fbH);
        bloom.beginScene();

        const float aspect = fbH > 0 ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0f;
        const glm::mat4 proj = glm::perspective(glm::radians(config::kFoVDegrees), aspect,
                                                config::kZNear, config::kZFar);
        const glm::mat4 viewProj = proj * camera.view();

        sky.sunDirection = -atmo.toSun; // the sky draws the sun
        sky.horizonColor = atmo.horizon;
        sky.zenithColor = atmo.zenith;

        sky.render(viewProj, camera.position);
        ground.render(viewProj, camera.position);
        props.begin(viewProj, camera.position);
        atmo.uploadCurrent();
        worldRenderer.render(props, world.activeProps());
        bot.render(viewProj, camera.position);
        props.begin(viewProj, camera.position); // bot.render switched shader programs, so bind the prop one again
        atmo.uploadCurrent();
        bot.renderAccessories(props);

        const float pixelScale = static_cast<float>(fbH) / (2.0f * std::tan(glm::radians(config::kFoVDegrees) * 0.5f));
        qi.render(viewProj, camera.position, bot.position, atmo.clock, atmo.nightness, pixelScale, atmo.qiAmount);

        if (rt.enabled)
        {
            rt.beginMirror();
            bot.mirrored = true;
            glFrontFace(GL_CW); // mirroring flips the triangle winding
            bot.render(viewProj, camera.position);
            props.begin(viewProj, camera.position);
            atmo.uploadCurrent();
            bot.renderAccessories(props);

            glFrontFace(GL_CCW);
            bot.mirrored = false;
            rt.endMirror();
            rt.updateScene(world.activeProps(), bot.position);
            rt.compute(bloom.sceneDepthTexture(), glm::inverse(viewProj), camera.position, keyDirection,
                       bot.position, bot.uniformScale * 75.0f, static_cast<float>(glfwGetTime()));
        }

        bloom.rtOn = rt.enabled;
        bloom.rtShadowTex = rt.shadowTexture();
        bloom.rtPoolTex = rt.poolTexture();
        bloom.rtShadowStrength = rt.shadowStrength * atmo.shadowFade;

        if (ssao.enabled)
            ssao.compute(bloom.sceneDepthTexture(), proj);
        bloom.endScene(ssao.aoTexture(), ssao.enabled ? ssao.strength : 0.0f, ssao.showAO);

        panel.draw(bloom, ssao, rt, world.activeChunks().size(), world.activeProps().size());
        panel.render();

        const bool bDown = glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS;
        if (bDown && !bWasDown)
            bloom.enabled = !bloom.enabled;
        bWasDown = bDown;

        const bool oDown = glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS;
        if (oDown && !oWasDown)
            ssao.enabled = !ssao.enabled;
        oWasDown = oDown;

        const bool vDown = glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS;
        if (vDown && !vWasDown)
            ssao.showAO = !ssao.showAO;
        vWasDown = vDown;

        // FPS in the title
        ++frames;
        fpsTimer += dt;
        if (fpsTimer > 2.0)
        {
            std::ostringstream title;
            title << std::fixed << std::setprecision(2) << "Boundless Dao | FPS: "
                  << frames / fpsTimer << " | chunks: " << world.activeChunks().size();
            glfwSetWindowTitle(window, title.str().c_str());
            frames = 0;
            fpsTimer = 0.0;
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // The cleanup crew
    worldRenderer.cleanup();
    props.cleanup();

    ground.cleanup();
    sky.cleanup();
    qi.cleanup();

    bot.cleanup();
    shadow.cleanup();
    bloom.cleanup();
    ssao.cleanup();
    rt.cleanup();
    panel.cleanup();

    glDeleteTextures(1, &grassTexture);

    glfwTerminate();
    return 0;
}
