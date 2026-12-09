#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D scene;
uniform sampler2D bloom;
uniform sampler2D ao;
uniform sampler2D rtShadow;
uniform sampler2D rtPool;
uniform float strength;          // bloom strength
uniform float aoStrength;        // 0 = off, 1 = full
uniform float showAO;            // 1 = display the occlusion only (debug)
uniform float rtOn;              // 1 = ray-traced shadows and pools active
uniform float rtShadowStrength;  // how much of the scene colour a full shadow removes

void main() {
    float occlusion = mix(1.0, texture(ao, uv).r, aoStrength);
    if (showAO > 0.5) {
        fragColor = vec4(vec3(occlusion), 1.0);
        return;
    }
    vec3 c = texture(scene, uv).rgb * occlusion;

    if (rtOn > 0.5) {
        float s = texture(rtShadow, uv).r;
        c *= 1.0 - rtShadowStrength * (1.0 - s);
        vec4 pool = texture(rtPool, uv);
        c = mix(c, pool.rgb, pool.a);
    }

    c += texture(bloom, uv).rgb * strength;
    fragColor = vec4(c, 1.0);
}
