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
uniform vec3 sunColor;
uniform vec3 ambientSky;
uniform vec3 ambientGround;
uniform float mistDensity;   // fog thickness at y = 0
uniform float mistFalloff;   // how quickly it thins with height
uniform float mistNoise;     // 0 = even, 1 = patchy
uniform vec3 mistColor;
uniform vec2 mistWind;       // drift offset in world units
uniform sampler2DShadow shadowMap;      // near cascade: sharp, around the player
uniform sampler2DShadow shadowMapFar;   // far cascade: wide, covers the distance
uniform mat4 lightVP;
uniform mat4 lightVPFar;
uniform float shadowTexel;              // 1 / shadow map size (same for both)
uniform float shadowWorldTexel;         // world units per texel, near map
uniform float shadowWorldTexelFar;      // world units per texel, far map
uniform vec3 fogCenter;      // the player: fog is measured from here, not from the camera
uniform vec3 zenithColor;    // sky colour overhead
uniform vec3 skyToSun;       // unit vector toward the sun
uniform vec3 skyGlow;        // sun glow colour, as the sky draws it
uniform int lightCount;
uniform vec4 lightPos[8];   // xyz position, w = brightness
uniform vec3 lightColor;
uniform float lightRadius;
uniform int material;   // 0 = plain colour, 1..9 = textured
uniform sampler2D matTex1;  // bark
uniform sampler2D matTex2;  // bamboo
uniform sampler2D matTex3;  // boulder rock
uniform sampler2D matTex4;  // mossy brick pillar
uniform sampler2D matTex5;  // peak rock
uniform sampler2D matTex6;  // plaster
uniform sampler2D matTex7;  // brick
uniform sampler2D matTex8;  // roof tiles
uniform sampler2D matTex9;  // snow

vec3 matSample(vec2 uv) {
    if (material == 1) return texture(matTex1, uv).rgb;
    if (material == 2) return texture(matTex2, uv).rgb;
    if (material == 3) return texture(matTex3, uv).rgb;
    if (material == 4) return texture(matTex4, uv).rgb;
    if (material == 5) return texture(matTex5, uv).rgb;
    if (material == 6) return texture(matTex6, uv).rgb;
    if (material == 7) return texture(matTex7, uv).rgb;
    if (material == 8) return texture(matTex8, uv).rgb;
    return texture(matTex9, uv).rgb;
}

// World units covered by one repeat of each texture. Bigger = larger pattern.
float matScale() {
    if (material == 1) return 30.0;  // bark
    if (material == 2) return 14.0;  // bamboo
    if (material == 3) return 50.0;  // boulder
    if (material == 4) return 40.0;  // pillar
    if (material == 5) return 90.0;  // peak
    if (material == 6) return 45.0;  // plaster
    if (material == 7) return 35.0;  // brick
    if (material == 8) return 28.0;  // roof
    return 60.0;                      // snow
}

// Triplanar: project the texture along X, Y and Z in world space and blend by the surface normal
vec3 triplanar(vec3 p, vec3 n) {
    vec3 w = pow(abs(n), vec3(4.0));
    w /= (w.x + w.y + w.z);
    float s = matScale();
    return matSample(p.zy / s) * w.x + matSample(p.xz / s) * w.y + matSample(p.xy / s) * w.z;
}


vec3 lanternLight(vec3 wPos, vec3 n) {
    vec3 sum = vec3(0.0);
    for (int i = 0; i < lightCount; ++i) {
        vec3 d = lightPos[i].xyz - wPos;
        float dist = length(d);
        float att = clamp(1.0 - dist / lightRadius, 0.0, 1.0);
        att *= att;
        float ndl = max(dot(n, d / max(dist, 0.001)), 0.0) * 0.8 + 0.2; // wrapped, so shaded sides aren't black
        sum += lightColor * lightPos[i].w * att * ndl;
    }
    return sum;
}



float shadowLookup(sampler2DShadow map, mat4 vp, vec3 p, float bias, out float edge) {
    vec4 lp = vp * vec4(p, 1.0);
    vec3 proj = lp.xyz / lp.w * 0.5 + 0.5;
    edge = max(abs(proj.x - 0.5), abs(proj.y - 0.5)) * 2.0;
    if (edge >= 1.0 || proj.z > 1.0) return 1.0;

    float sum = 0.0;
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y)
            sum += texture(map, vec3(proj.xy + vec2(x, y) * shadowTexel, proj.z - bias));
    return sum / 9.0;
}

// 1.0 = fully lit, 0.0 = fully shadowed. L points TOWARD the light.
float shadowFactor(vec3 wPos, vec3 n, vec3 L) {
    float slope = 1.0 - clamp(dot(n, L), 0.0, 1.0);

    float edgeNear;
    float sNear = shadowLookup(shadowMap, lightVP,
                               wPos + n * (shadowWorldTexel * (1.3 + 3.8 * slope)), 0.0005, edgeNear);

    // hand over from the sharp near map to the wide far map as the near map runs out
    float w = smoothstep(0.40, 0.92, edgeNear);
    if (w <= 0.0) return sNear;

    float edgeFar;
    float sFar = shadowLookup(shadowMapFar, lightVPFar,
                              wPos + n * (shadowWorldTexelFar * (0.9 + 2.2 * slope)), 0.00025, edgeFar);
    sFar = mix(sFar, 1.0, smoothstep(0.85, 1.0, edgeFar)); // fade out at the far map's own edge
    return mix(sNear, sFar, w);
}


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

    // Everything is measured from the player, so orbiting the camera never moves the mist
    float d = length(wPos - fogCenter);
    float dy = wPos.y - fogCenter.y;

    // Exponential height fog, integrated exactly along the line from the player to the point
    float t = mistFalloff * dy;
    float f = abs(t) > 1e-4 ? (1.0 - exp(-t)) / t : 1.0;

    // Drifting patches so it reads as mist rather than a flat haze
    float n = mFbm((wPos.xz + mistWind) * 0.0035);
    float patch = mix(1.0, 0.25 + 1.5 * n, mistNoise);

    float amount = mistDensity * patch * exp(-mistFalloff * fogCenter.y) * d * f;
    float fog = 1.0 - exp(-amount);

    // A gentle glow toward the light (kept small so it doesn't visibly change as you turn)
    vec3 viewDir = normalize(wPos - cameraPos);
    float toward = pow(max(dot(viewDir, skyToSun), 0.0), 6.0);

    return mix(colour, mistColor * (1.0 + 0.25 * toward), fog);
}

// The exact colour sky.frag draws in this direction: horizon-to-zenith gradient plus the sun glow
vec3 skyFogColour(vec3 viewDir) {
    float g = pow(clamp(viewDir.y, 0.0, 1.0), 0.45);
    vec3 sky = mix(fogColor, zenithColor, g);
    float s = max(dot(viewDir, skyToSun), 0.0);
    sky += skyGlow * (pow(s, 64.0) * 0.35 + pow(s, 8.0) * 0.12);
    return min(sky, vec3(1.0));
}

// Distance fog toward the sky, measured from the player. Eases in, finishes smoothly at fogEnd.
vec3 applyDistanceFog(vec3 colour, vec3 wPos) {
    vec3 rd = wPos - cameraPos;
    float dist = length(wPos - fogCenter);
    float t = clamp((dist - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
    float f = 1.0 - exp(-4.0 * t * t);
    f = mix(f, 1.0, smoothstep(0.8, 1.0, t));
    return mix(colour, skyFogColour(rd / max(length(rd), 0.001)), f);
}


void main() {
    vec3 n = normalize(worldNormal);
    vec3 l = normalize(-sunDirection);

    // Lambert diffuse from the sun, darkened where the shadow map says the sun is blocked
    float shadow = shadowFactor(worldPos, n, l);
    float diffuse = max(dot(n, l), 0.0) * shadow;

    // Sky/ground ambient so shadows are not black (ambient is never shadowed)
    float hemi = 0.5 + 0.5 * n.y;
    vec3 ambient = mix(ambientGround, ambientSky, hemi);

    vec3 albedo = colour;
    if (material != 0)
        albedo = triplanar(worldPos, n) * colour; // for textured parts, colour is just a brightness tint
    vec3 lit = albedo * (ambient + sunColor * diffuse * 0.8 + lanternLight(worldPos, n));

    // Colours brighter than 1.0 mark glowing parts (lanterns): show them at full brightness so bloom picks them up
    float emissive = step(1.5, max(colour.r, max(colour.g, colour.b)));
    lit = mix(lit, colour, emissive);


    // Ground haze first, then distance fog into the sky (same as the ground)
    vec3 col = applyMist(lit, worldPos);
    col = applyDistanceFog(col, worldPos);
    finalColor = vec4(col, 1.0);
}
