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
uniform vec3 sunColor;
uniform vec3 ambientSky;
uniform vec3 ambientGround;
uniform float mistDensity;   // fog thickness at y = 0
uniform float mistFalloff;   // how quickly it thins with height
uniform float mistNoise;     // 0 = even, 1 = patchy
uniform vec3 mistColor;
uniform vec2 mistWind;       // drift offset in world units

float mHash(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float mNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(mHash(i), mHash(i + vec2(1.0, 0.0)), f.x),
               mix(mHash(i + vec2(0.0, 1.0)), mHash(i + vec2(1.0, 1.0)), f.x), f.y);
}

float mFbm(vec2 p) {
    float v = 0.0, a = 0.5;
    for (int i = 0; i < 3; ++i) {
        v += a * mNoise(p);
        p = p * 2.03 + 17.0;
        a *= 0.5;
    }
    return v; // roughly 0..0.9
}

vec3 applyMist(vec3 colour, vec3 wPos) {
    if (mistDensity <= 0.0) return colour;

    vec3 rd = wPos - cameraPos;
    float d = length(rd);

    // Exponential height fog, integrated exactly along the view ray
    float t = mistFalloff * rd.y;
    float f = abs(t) > 1e-4 ? (1.0 - exp(-t)) / t : 1.0;

    // Drifting patches so it reads as mist rather than a flat haze
    float n = mFbm((wPos.xz + mistWind) * 0.0035);
    float patch = mix(1.0, 0.25 + 1.5 * n, mistNoise);

    float amount = mistDensity * patch * exp(-mistFalloff * cameraPos.y) * d * f;
    float fog = 1.0 - exp(-amount);

    // Brighter when looking toward the light
    vec3 viewDir = rd / max(d, 0.001);
    float toward = pow(max(dot(viewDir, normalize(-sunDirection)), 0.0), 6.0);

    return mix(colour, mistColor * (1.0 + 0.8 * toward), fog);
}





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
    return mix(shadow, 1.0, smoothstep(0.55, 0.95, edge));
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
    vec3 ambient = mix(ambientGround, ambientSky, 0.5 + 0.5 * n.y);
    colour *= ambient * 0.9 + sunColor * diffuse * 0.55 * lit;



    // Distance fog toward the sky colour
    float dist = length(worldPos - cameraPos);
    float fog = clamp((dist - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
    colour = mix(colour, fogColor, fog);
    colour = applyMist(colour, worldPos);

    finalColor = vec4(colour, 1.0);
}
