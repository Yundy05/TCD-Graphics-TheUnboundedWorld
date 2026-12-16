#version 330 core

in vec3 worldPos;
in vec3 worldNormal;
in vec3 regionColour;

out vec4 finalColor;

uniform vec3 sunDirection;
uniform vec3 cameraPos;
uniform vec3 fogColor;
uniform float fogStart;
uniform float fogEnd;
uniform sampler2DShadow shadowMap;
uniform mat4 lightVP;
uniform float shadowTexel;

float shadowFactor(vec3 wPos, vec3 n, vec3 L) {
    float cosT = clamp(dot(n, L), 0.0, 1.0);
    vec3 p = wPos + n * (0.5 + 1.5 * (1.0 - cosT));

    vec4 lp = lightVP * vec4(p, 1.0);
    vec3 proj = lp.xyz / lp.w * 0.5 + 0.5;
    if (proj.z > 1.0) return 1.0;

    float sum = 0.0;
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
            sum += texture(shadowMap, vec3(proj.xy + vec2(x, y) * shadowTexel, proj.z - 0.0005));
    float shadow = sum / 9.0;

    float edge = max(abs(proj.x - 0.5), abs(proj.y - 0.5)) * 2.0;
    return mix(shadow, 1.0, smoothstep(0.85, 1.0, edge));
}

void main() {
    vec3 n = normalize(worldNormal);
    vec3 l = normalize(-sunDirection);

    float shadow = shadowFactor(worldPos, n, l);
    float diffuse = max(dot(n, l), 0.0) * shadow;

    float hemi = 0.5 + 0.5 * n.y;
    vec3 ambient = mix(vec3(0.22, 0.25, 0.28), vec3(0.45, 0.50, 0.55), hemi);

    vec3 lit = regionColour * (ambient + vec3(1.0, 0.95, 0.85) * diffuse * 0.8);

    float dist = length(worldPos - cameraPos);
    float fog = clamp((dist - fogStart) / (fogEnd - fogStart), 0.0, 1.0);

    finalColor = vec4(mix(lit, fogColor, fog), 1.0);
}
