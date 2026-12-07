// Boundless Dao - CSU4405 final project (Tracing the Unbounded World)
#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iomanip>
#include <iostream>
#include <sstream>

#include "app/Config.h"
#include "camera/Camera.h"
#include "world/ChunkManager.h"

#include "render/Ground.h"
#include "render/Mesh.h"
#include "render/PropRenderer.h"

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

    if (gladLoadGL(glfwGetProcAddress) == 0)
    {
        std::cerr << "Failed to initialise OpenGL context." << std::endl;
        return -1;
    }

    glClearColor(0.72f, 0.80f, 0.86f, 1.0f); // pale morning-sky placeholder
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    Camera camera;
    ChunkManager world;

    Ground ground;
    if (!ground.init(std::string(DAO_SHADER_DIR) + "/world/ground.vert",
                     std::string(DAO_SHADER_DIR) + "/world/ground.frag"))
    {
        glfwTerminate();
        return -1;
    }

    PropRenderer props;
    if (!props.init(std::string(DAO_SHADER_DIR) + "/world/prop.vert",
                    std::string(DAO_SHADER_DIR) + "/world/prop.frag"))
    {
        glfwTerminate();
        return -1;
    }
    Mesh cube = Mesh::makeCube();
    Mesh cone = Mesh::makeCone();

    double lastTime = glfwGetTime();
    double fpsTimer = 0.0;
    unsigned long frames = 0;

    while (!glfwWindowShouldClose(window))
    {
        const double now = glfwGetTime();
        const float dt = static_cast<float>(now - lastTime);
        lastTime = now;

        camera.update(window, dt);
        world.update(camera.position);

        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        glViewport(0, 0, fbW, fbH);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const float aspect = fbH > 0 ? static_cast<float>(fbW) / static_cast<float>(fbH) : 1.0f;
        const glm::mat4 proj = glm::perspective(glm::radians(config::kFoVDegrees), aspect,
                                                config::kZNear, config::kZFar);
        const glm::mat4 viewProj = proj * camera.view();

        ground.render(viewProj, camera.position);

        // Temporary test objects (step 2). Step 3 replaces this with per-chunk props.
        props.begin(viewProj, camera.position);
        props.draw(cone, glm::translate(glm::mat4(1.0f), glm::vec3(0, 0, -100)) * glm::scale(glm::mat4(1.0f), glm::vec3(60, 160, 60)),
                   glm::vec3(0.35f, 0.55f, 0.45f));
        props.draw(cone, glm::translate(glm::mat4(1.0f), glm::vec3(-120, 0, -250)) * glm::scale(glm::mat4(1.0f), glm::vec3(80, 300, 80)),
                   glm::vec3(0.50f, 0.50f, 0.55f));
        props.draw(cube, glm::translate(glm::mat4(1.0f), glm::vec3(100, 0, -180)) * glm::scale(glm::mat4(1.0f), glm::vec3(50, 70, 50)),
                   glm::vec3(0.70f, 0.30f, 0.25f));
        props.draw(cube, glm::translate(glm::mat4(1.0f), glm::vec3(200, 100, -300)) * glm::scale(glm::mat4(1.0f), glm::vec3(60, 40, 60)),
                   glm::vec3(0.80f, 0.75f, 0.60f));

        // TODO Phase 2: for each chunk in world.activeChunks() draw world.generateProps(chunk)
        // TODO Phase 1: character.update(time); character.render(viewProj);

        // FPS in the title (required by guideline Q1: min 15 FPS)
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
    cube.cleanup();
    cone.cleanup();
    props.cleanup();

    ground.cleanup();

    glfwTerminate();
    return 0;
}
