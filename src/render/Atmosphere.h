#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>

// One shared description of the sky and light for the current time of day.
class Atmosphere
{
public:
    // ---- controls (the panel edits these) ----
    float timeOfDay = 9.5f; // hours: 6 sunrise, 12 noon, 18 sunset
    bool autoAdvance = true;
    float hoursPerMinute = 6.0f; // 6 -> a full day lasts 4 real minutes
    float sunScale = 1.0f;
    float ambientScale = 1.0f;
    bool mistEnabled = true;
    float mistDensity = 0.0012f;     // thickness of the fog at y = 0
    float mistFalloff = 0.010f;      // how fast it thins with height (higher = hugs the ground)
    float mistNoise = 0.6f;          // 0 = even fog, 1 = very patchy
    float mistWindSpeed = 8.0f;      // drift speed of the patches
    float shadowRadius = 450.0f;     // near (sharp) shadow map reach around the player
    float shadowFarRadius = 2600.0f; // far shadow map reach
    static constexpr int kMaxLights = 8;
    float lanternGlow = 1.0f;     // panel: lantern brightness
    float lanternRadius = 240.0f; // how far a lantern's light reaches
    float qiAmount = 0.8f;        // panel: how much ambient qi (0..1)
    int lightCount = 0;
    glm::vec4 lightPos[kMaxLights]{}; // xyz position, w = brightness (with flicker)
    glm::vec3 lightColor{1.0f, 0.68f, 0.30f};

    // ---- derived by update() ----
    glm::vec3 toSun{0.5f, 0.7f, 0.45f};          // unit vector at the sun (below the horizon at night)
    glm::vec3 lightTravel{-0.5f, -0.7f, -0.45f}; // direction the key light travels (sun by day, moon by night)
    glm::vec3 sunColor{1.0f, 0.95f, 0.85f};      // key light colour times intensity
    glm::vec3 ambientSky{0.45f, 0.50f, 0.54f};
    glm::vec3 ambientGround{0.22f, 0.25f, 0.27f};
    glm::vec3 horizon{0.72f, 0.80f, 0.86f};
    glm::vec3 zenith{0.30f, 0.50f, 0.85f};
    glm::vec3 fogColor{0.72f, 0.80f, 0.86f};
    float nightness = 0.0f;  // 0 day, 1 night (stars)
    float shadowFade = 1.0f; // scales ray-traced shadow darkness (weaker under moonlight)
    glm::vec3 mistColor{0.71f, 0.83f, 0.89f};
    glm::vec2 mistWind{0.0f};
    float clock = 0.0f;
    glm::vec3 fogCenter{0.0f}; // set from main every frame: fog and mist are measured from here (the player)
    glm::vec3 skyGlow{0.0f};   // the sun's glow colour

    void update(float dt)
    {
        if (autoAdvance)
        {
            timeOfDay += dt * hoursPerMinute / 60.0f;
            timeOfDay = std::fmod(timeOfDay, 24.0f);
            if (timeOfDay < 0.0f)
                timeOfDay += 24.0f;
        }

        // The sun rises at 6, peaks at 12, sets at 18, on a path tilted a little toward +z
        const float a = (timeOfDay - 6.0f) / 24.0f * 6.28318531f;
        toSun = glm::normalize(glm::vec3(std::cos(a) * 0.85f, std::sin(a), 0.45f));
        const float e = toSun.y; // elevation: 0 at the horizon, 1 straight up
                                 // Same tint and fade as sky.frag, so distant fog can match the sky behind it exactly
        skyGlow = glm::mix(glm::vec3(1.0f, 0.55f, 0.30f), glm::vec3(1.0f, 0.92f, 0.75f), smooth(0.0f, 0.35f, e)) *
                  smooth(-0.05f, 0.08f, e);

        // Sky colours: night -> dusk/dawn -> day
        const glm::vec3 nightH(0.05f, 0.06f, 0.13f), nightZ(0.01f, 0.015f, 0.05f);
        const glm::vec3 duskH(0.95f, 0.55f, 0.38f), duskZ(0.22f, 0.30f, 0.55f);
        const glm::vec3 dayH(0.72f, 0.80f, 0.86f), dayZ(0.30f, 0.50f, 0.85f);
        const float toDusk = smooth(-0.20f, 0.0f, e);
        const float toDay = smooth(0.0f, 0.30f, e);
        horizon = glm::mix(glm::mix(nightH, duskH, toDusk), dayH, toDay);
        zenith = glm::mix(glm::mix(nightZ, duskZ, toDusk), dayZ, toDay);
        fogColor = horizon; // fog must equal the horizon so distant props melt into the sky
        nightness = 1.0f - smooth(-0.25f, 0.05f, e);

        // Key light: the sun by day, the moon (opposite the sun) by night
        const float sunI = smooth(-0.02f, 0.20f, e);
        const float moonI = smooth(-0.02f, 0.20f, -e);
        const glm::vec3 sunTint = glm::mix(glm::vec3(1.0f, 0.55f, 0.30f), glm::vec3(1.0f, 0.95f, 0.85f),
                                           smooth(0.0f, 0.35f, e));
        const glm::vec3 moonTint(0.45f, 0.55f, 0.95f);
        sunColor = sunTint * (sunI * sunScale) + moonTint * (0.30f * moonI);

        glm::vec3 key = (e >= 0.0f) ? toSun : -toSun;
        key.y = std::max(key.y, 0.22f); // keep shadows from stretching to infinity near the horizon
        key = glm::normalize(key);
        lightTravel = -key;

        shadowFade = glm::clamp(sunI + 0.35f * moonI, 0.0f, 1.0f);

        ambientSky = (horizon * 0.62f + glm::vec3(0.015f, 0.025f, 0.06f) * nightness) * ambientScale;
        ambientGround = ambientSky * 0.5f;

        clock += dt;
        mistWind = glm::vec2(1.0f, 0.4f) * (clock * mistWindSpeed);
        // pale teal that follows the sky, a little darker at night
        mistColor = horizon * 0.92f + glm::vec3(0.05f, 0.09f, 0.10f) * (1.0f - 0.7f * nightness);
    }

    // Sends the lighting uniforms to whichever shader program is currently bound.
    // Uniforms a program does not declare are skipped, so this is safe to call anywhere.
    void uploadCurrent() const
    {
        GLint prog = 0;
        glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
        if (!prog)
            return;
        auto set3 = [&](const char *name, const glm::vec3 &v)
        {
            const GLint loc = glGetUniformLocation(prog, name);
            if (loc >= 0)
                glUniform3fv(loc, 1, &v[0]);
        };
        set3("sunColor", sunColor);
        set3("ambientSky", ambientSky);
        set3("ambientGround", ambientGround);
        set3("fogColor", fogColor);
        set3("sunDirection", lightTravel);
        set3("fogCenter", fogCenter);
        set3("zenithColor", zenith);
        set3("skyToSun", toSun);
        set3("skyGlow", skyGlow);

        auto set1 = [&](const char *name, float v)
        {
            const GLint loc = glGetUniformLocation(prog, name);
            if (loc >= 0)
                glUniform1f(loc, v);
        };
        set1("mistDensity", mistEnabled ? mistDensity : 0.0f);
        set1("mistFalloff", mistFalloff);
        set1("mistNoise", mistNoise);
        set3("mistColor", mistColor);
        const GLint windLoc = glGetUniformLocation(prog, "mistWind");
        if (windLoc >= 0)
            glUniform2fv(windLoc, 1, &mistWind[0]);
        const GLint countLoc = glGetUniformLocation(prog, "lightCount");
        if (countLoc >= 0)
            glUniform1i(countLoc, lightCount);
        const GLint posLoc = glGetUniformLocation(prog, "lightPos[0]");
        if (posLoc >= 0 && lightCount > 0)
            glUniform4fv(posLoc, lightCount, &lightPos[0].x);
        set3("lightColor", lightColor);
        set1("lightRadius", lanternRadius);
    }

private:
    static float smooth(float e0, float e1, float x)
    {
        const float t = glm::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    }
};

inline Atmosphere &atmosphere()
{
    static Atmosphere instance;
    return instance;
}
