#include "ui/ControlPanel.h"

#include <glad/gl.h> 
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "render/BloomPass.h"
#include "render/SSAOPass.h"
#include "render/RayTracePass.h"

bool ControlPanel::init(GLFWwindow *window)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui::GetIO().IniFilename = nullptr; // do not write imgui.ini next to the executable
    ImGui::GetStyle().WindowRounding = 6.0f;
    ImGui::GetStyle().Alpha = 0.94f;

    if (!ImGui_ImplGlfw_InitForOpenGL(window, true))
        return false;
    return ImGui_ImplOpenGL3_Init("#version 330");
}

void ControlPanel::beginFrame()
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

bool ControlPanel::wantsMouse() const
{
    return visible && ImGui::GetIO().WantCaptureMouse;
}

void ControlPanel::draw(BloomPass &bloom, SSAOPass &ssao, RayTracePass &rt, size_t chunks, size_t props)
{
    if (!visible)
        return;

    ImGui::SetNextWindowPos(ImVec2(16, 16), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(360, 0), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Boundless Dao controls (Tab hides)", &visible))
    {
        ImGui::End();
        return;
    }

    const ImGuiIO &io = ImGui::GetIO();

    if (ImGui::CollapsingHeader("Performance", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Text("%.1f FPS  (%.2f ms)", io.Framerate, 1000.0f / io.Framerate);
        ImGui::Text("Chunks loaded: %zu", chunks);
        ImGui::Text("Props loaded:  %zu", props);
    }

    if (ImGui::CollapsingHeader("Bloom", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Checkbox("Enabled##bloom", &bloom.enabled);
        ImGui::SliderFloat("Threshold", &bloom.threshold, 0.2f, 3.0f);
        ImGui::SliderFloat("Soft knee", &bloom.knee, 0.0f, 1.0f);
        ImGui::SliderFloat("Strength##bloom", &bloom.strength, 0.0f, 3.0f);
        ImGui::SliderInt("Blur passes", &bloom.iterations, 1, 8);
    }

    if (ImGui::CollapsingHeader("Ambient occlusion", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Checkbox("Enabled##ao", &ssao.enabled);
        ImGui::Checkbox("Show occlusion only", &ssao.showAO);
        ImGui::SliderFloat("Strength##ao", &ssao.strength, 0.0f, 2.0f);
        ImGui::SliderFloat("Radius", &ssao.radius, 1.0f, 30.0f);
        ImGui::SliderFloat("Bias", &ssao.bias, 0.0f, 5.0f);
        ImGui::SliderFloat("Contrast", &ssao.power, 0.5f, 4.0f);
        ImGui::SliderFloat("Fade distance", &ssao.fadeEnd, 200.0f, 2000.0f);
        ssao.fadeStart = ssao.fadeEnd * 0.5f;
    }

    if (ImGui::CollapsingHeader("Ray tracing", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Checkbox("Enabled##rt", &rt.enabled);
        ImGui::SliderFloat("Shadow darkness", &rt.shadowStrength, 0.0f, 1.0f);
        ImGui::SliderFloat("Sun softness", &rt.sunAngularRadius, 0.005f, 0.2f, "%.3f rad");
    }

    ImGui::Separator();
    ImGui::TextDisabled("Keys: B bloom, O AO, V AO view, T ray tracing, F fly");
    ImGui::End();
}

void ControlPanel::render()
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void ControlPanel::cleanup()
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}
