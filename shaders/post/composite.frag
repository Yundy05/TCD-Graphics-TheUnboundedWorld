#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D scene;
uniform sampler2D bloom;
uniform sampler2D ao;
uniform float strength;     // bloom strength
uniform float aoStrength;   // 0 = off, 1 = full
uniform float showAO;       // 1 = display the occlusion only (debug)

void main() {
    float occlusion = mix(1.0, texture(ao, uv).r, aoStrength);
    if (showAO > 0.5) {
        fragColor = vec4(vec3(occlusion), 1.0);
        return;
    }
    vec3 c = texture(scene, uv).rgb * occlusion + texture(bloom, uv).rgb * strength;
    fragColor = vec4(c, 1.0);
}
