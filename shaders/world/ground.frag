#version 330 core

in vec3 worldPos;

out vec4 finalColor;

uniform vec3 cameraPos;
uniform vec3 fogColor;

uniform float tileSize;
uniform float fogStart;
uniform float fogEnd;
uniform sampler2DShadow shadowMap;
uniform mat4 lightVP;
uniform float shadowTexel;   // 1.0 / shadow map size
uniform vec3 sunDirection;
uniform sampler2D groundTex;



// 1.0 = fully lit, 0.0 = fully shadowed. L points TOWARD the sun.
float shadowFactor(vec3 wPos, vec3 n, vec3 L) {
    float cosT = clamp(dot(n, L), 0.0, 1.0);
    vec3 p = wPos + n * (0.5 + 1.5 * (1.0 - cosT));   // normal-offset bias (world units)

    vec4 lp = lightVP * vec4(p, 1.0);
    vec3 proj = lp.xyz / lp.w * 0.5 + 0.5;
    if (proj.z > 1.0) return 1.0;

    float sum = 0.0;
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
            sum += texture(shadowMap, vec3(proj.xy + vec2(x, y) * shadowTexel, proj.z - 0.0005));
    float shadow = sum / 9.0;

    // Fade out near the edge of the map so there is no visible cut-off
    float edge = max(abs(proj.x - 0.5), abs(proj.y - 0.5)) * 2.0;
    return mix(shadow, 1.0, smoothstep(0.85, 1.0, edge));
}

void main() {

    // Texture mapping: UVs come from world position so the texture stays fixed in the world.
    // Two scales are combined so the repetition is hard to spot.
    vec3 detail = texture(groundTex, worldPos.xz / 40.0).rgb;
    vec3 macro  = texture(groundTex, worldPos.xz / 173.0 + vec2(0.37, 0.71)).rgb;
    vec3 colour = detail * (0.6 + 0.8 * dot(macro, vec3(0.333)));

    // Normal of the actual rendered terrain triangle.
    vec3 n = normalize(cross(dFdx(worldPos), dFdy(worldPos)));
    if (n.y < 0.0)
        n = -n;

    vec3 L = normalize(-sunDirection);
    float lit = shadowFactor(worldPos, n, L);

    float diffuse = max(dot(n, L), 0.0);
    colour *= (0.55 + 0.45 * diffuse) * mix(0.55, 1.0, lit);


    // Distance fog toward the sky colour
    float dist = length(worldPos - cameraPos);
    float fog = clamp((dist - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
    colour = mix(colour, fogColor, fog);

    finalColor = vec4(colour, 1.0);
}
