#version 330 core

in vec2 ndc;

out vec4 finalColor;

uniform mat4 invViewProj;
uniform vec3 cameraPos;
uniform vec3 sunDirection;   // direction the sunlight travels
uniform vec3 horizonColor;   // equals the fog colour
uniform vec3 zenithColor;
uniform float starAmount;    // 0 by day, 1 at night

float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

void main() {
    vec4 farPoint = invViewProj * vec4(ndc, 1.0, 1.0);
    vec3 dir = normalize(farPoint.xyz / farPoint.w - cameraPos);

    float t = pow(clamp(dir.y, 0.0, 1.0), 0.45);
    vec3 sky = mix(horizonColor, zenithColor, t);

    // Stars: a jittered point in each cell of an azimuth/elevation grid
    if (starAmount > 0.01 && dir.y > 0.0) {
        vec2 g = vec2(atan(dir.z, dir.x), asin(clamp(dir.y, -1.0, 1.0))) * 70.0;
        vec2 cell = floor(g);
        vec2 f = fract(g) - 0.5;
        float h = hash12(cell);
        vec2 off = (vec2(hash12(cell + 7.1), hash12(cell + 13.7)) - 0.5) * 0.6;
        float star = step(0.975, h) * smoothstep(0.22, 0.0, length(f - off));
        float bright = 0.6 + 0.8 * fract(h * 37.0);
        sky += vec3(0.85, 0.90, 1.0) * star * bright * starAmount * smoothstep(0.02, 0.25, dir.y);
    }

    // Sun, fading out as it drops below the horizon
    vec3 toSun = normalize(-sunDirection);
    float s = max(dot(dir, toSun), 0.0);
    float sunUp = smoothstep(-0.05, 0.08, toSun.y);
    vec3 sunTint = mix(vec3(1.0, 0.55, 0.30), vec3(1.0, 0.92, 0.75), smoothstep(0.0, 0.35, toSun.y));
    float disc = smoothstep(0.9993, 0.9998, s);
    float glow = pow(s, 64.0) * 0.35 + pow(s, 8.0) * 0.12;
    sky += sunTint * (glow + disc * 1.5) * sunUp;

    // Moon, always opposite the sun
    vec3 toMoon = -toSun;
    float m = max(dot(dir, toMoon), 0.0);
    float moonUp = smoothstep(-0.05, 0.08, toMoon.y);
    float moonDisc = smoothstep(0.9996, 0.9999, m);
    sky += vec3(0.85, 0.90, 1.0) * (moonDisc * 1.1 + pow(m, 200.0) * 0.15 + pow(m, 24.0) * 0.04) * moonUp;

    finalColor = vec4(min(sky, vec3(1.0)), 1.0);
}
