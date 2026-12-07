#version 330 core

in vec2 ndc;

out vec4 finalColor;

uniform mat4 invViewProj;
uniform vec3 cameraPos;
uniform vec3 sunDirection;   // direction the sunlight travels (same as the props use)
uniform vec3 horizonColor;   // must equal the fog colour
uniform vec3 zenithColor;

void main() {
    // Rebuild the world-space view direction for this pixel
    vec4 farPoint = invViewProj * vec4(ndc, 1.0, 1.0);
    vec3 dir = normalize(farPoint.xyz / farPoint.w - cameraPos);

    // Vertical gradient: horizon colour near y = 0, zenith colour overhead
    float t = pow(clamp(dir.y, 0.0, 1.0), 0.45);
    vec3 sky = mix(horizonColor, zenithColor, t);

    // Sun: a bright disc plus two layers of glow
    vec3 toSun = normalize(-sunDirection);
    float s = max(dot(dir, toSun), 0.0);
    vec3 sunColor = vec3(1.0, 0.92, 0.75);
    float disc = smoothstep(0.9993, 0.9998, s);
    float glow = pow(s, 64.0) * 0.35 + pow(s, 8.0) * 0.12;
    sky += sunColor * (glow + disc * 1.5);

    finalColor = vec4(min(sky, vec3(1.0)), 1.0);
}
