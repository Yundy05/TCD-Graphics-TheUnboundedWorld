#include "ui/ControlPanel.h"

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include "render/BloomPass.h"
#include "render/SSAOPass.h"
#include "render/RayTracePass.h"
#include "render/Atmosphere.h"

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

    if (ImGui::CollapsingHeader("Time of day", ImGuiTreeNodeFlags_DefaultOpen))
    {
        Atmosphere &a = atmosphere();
        ImGui::Checkbox("Advance time", &a.autoAdvance);
        ImGui::SliderFloat("Hour", &a.timeOfDay, 0.0f, 24.0f, "%.1f h");
        ImGui::SliderFloat("Speed (hours/min)", &a.hoursPerMinute, 0.5f, 120.0f, "%.1f",
                           ImGuiSliderFlags_Logarithmic);
        if (ImGui::Button("Dawn"))
            a.timeOfDay = 6.0f;
        ImGui::SameLine();
        if (ImGui::Button("Noon"))
            a.timeOfDay = 12.0f;
        ImGui::SameLine();
        if (ImGui::Button("Dusk"))
            a.timeOfDay = 18.0f;
        ImGui::SameLine();
        if (ImGui::Button("Midnight"))
            a.timeOfDay = 0.0f;
        ImGui::SliderFloat("Sun strength", &a.sunScale, 0.0f, 2.0f);
        ImGui::SliderFloat("Ambient light", &a.ambientScale, 0.2f, 3.0f);
    }

    if (ImGui::CollapsingHeader("Performance", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::Text("%.1f FPS  (%.2f ms)", io.Framerate, 1000.0f / io.Framerate);
        ImGui::Text("Chunks loaded: %zu", chunks);
        ImGui::Text("Props loaded:  %zu", props);
    }

    if (ImGui::CollapsingHeader("Mist", ImGuiTreeNodeFlags_DefaultOpen))
    {
        Atmosphere &a = atmosphere();
        ImGui::Checkbox("Enabled##mist", &a.mistEnabled);
        ImGui::SliderFloat("Density", &a.mistDensity, 0.0f, 0.004f, "%.4f");
        ImGui::SliderFloat("Height falloff", &a.mistFalloff, 0.002f, 0.03f, "%.3f");
        ImGui::SliderFloat("Patchiness", &a.mistNoise, 0.0f, 1.0f);
        ImGui::SliderFloat("Drift speed", &a.mistWindSpeed, 0.0f, 40.0f);
    }

    if (ImGui::CollapsingHeader("Glow", ImGuiTreeNodeFlags_DefaultOpen))
    {
        Atmosphere &a = atmosphere();
        ImGui::SliderFloat("Lantern light", &a.lanternGlow, 0.0f, 3.0f, "%.2f");
        ImGui::SliderFloat("Lantern reach", &a.lanternRadius, 80.0f, 500.0f, "%.0f");
        ImGui::SliderFloat("Ambient qi", &a.qiAmount, 0.0f, 1.0f, "%.2f");
    }

    if (ImGui::CollapsingHeader("Shadows", ImGuiTreeNodeFlags_DefaultOpen))
    {
        Atmosphere &a = atmosphere();
        ImGui::SliderFloat("Near distance", &a.shadowRadius, 150.0f, 1000.0f, "%.0f");
        ImGui::SliderFloat("Far distance", &a.shadowFarRadius, 1000.0f, 4000.0f, "%.0f");
        ImGui::Text("Units per texel: %.2f near, %.2f far",
                    2.0f * a.shadowRadius / 4096.0f, 2.0f * a.shadowFarRadius / 4096.0f);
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
