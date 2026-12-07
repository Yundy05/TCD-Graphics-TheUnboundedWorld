#version 330 core

in vec3 worldPos;
in vec3 worldNormal;

out vec4 finalColor;

uniform vec3 colour;
uniform vec3 sunDirection;   // direction the light travels
uniform vec3 cameraPos;
uniform vec3 fogColor;
uniform float fogStart;
uniform float fogEnd;

void main() {
    vec3 n = normalize(worldNormal);
    vec3 l = normalize(-sunDirection);

    // Lambert diffuse from the sun, plus a sky/ground ambient so shadows are not black
    float diffuse = max(dot(n, l), 0.0);
    float hemi = 0.5 + 0.5 * n.y;
    vec3 ambient = mix(vec3(0.22, 0.25, 0.28), vec3(0.45, 0.50, 0.55), hemi);

    vec3 lit = colour * (ambient + vec3(1.0, 0.95, 0.85) * diffuse * 0.8);

    // Same distance fog as the ground
    float dist = length(worldPos - cameraPos);
    float fog = clamp((dist - fogStart) / (fogEnd - fogStart), 0.0, 1.0);

    finalColor = vec4(mix(lit, fogColor, fog), 1.0);
}
