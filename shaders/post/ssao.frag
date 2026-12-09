#version 330 core

in vec2 uv;
out vec4 fragColor;   // r = openness (1 = unoccluded), g = distance from camera

uniform sampler2D depthTex;
uniform mat4 proj;
uniform vec4 projInfo;   // proj[0][0], proj[1][1], proj[2][2], proj[3][2]
uniform vec2 texel;      // 1 / size of the depth texture
uniform float radius;
uniform float bias;
uniform float power;
uniform float fadeStart;
uniform float fadeEnd;

const int SAMPLES = 16;

const float BAYER[16] = float[16](
     0.0,  8.0,  2.0, 10.0,
    12.0,  4.0, 14.0,  6.0,
     3.0, 11.0,  1.0,  9.0,
    15.0,  7.0, 13.0,  5.0);


// View-space position of the surface seen at screen coordinate p
vec3 viewPos(vec2 p) {
    float ndcZ = texture(depthTex, p).r * 2.0 - 1.0;
    float z = -projInfo.w / (ndcZ + projInfo.z);
    vec2 ndc = p * 2.0 - 1.0;
    return vec3(ndc.x * -z / projInfo.x, ndc.y * -z / projInfo.y, z);
}

// Interleaved gradient noise: a stable per-pixel value designed for screen space
float hash(vec2 p) {
    return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715))));
}


void main() {
    float d = texture(depthTex, uv).r;
    if (d >= 0.99999) {                     // sky: nothing to occlude
        fragColor = vec4(1.0, 100000.0, 0.0, 1.0);
        return;
    }

    vec3 P = viewPos(uv);

    // Surface normal from the depth neighbours, using the side with the smaller depth jump
    vec3 Pr = viewPos(uv + vec2(2.0 * texel.x, 0.0));
    vec3 Pl = viewPos(uv - vec2(2.0 * texel.x, 0.0));
    vec3 Pu = viewPos(uv + vec2(0.0, 2.0 * texel.y));
    vec3 Pd = viewPos(uv - vec2(0.0, 2.0 * texel.y));
    vec3 dx = abs(Pr.z - P.z) < abs(P.z - Pl.z) ? Pr - P : P - Pl;
    vec3 dy = abs(Pu.z - P.z) < abs(P.z - Pd.z) ? Pu - P : P - Pd;
    vec3 N = normalize(cross(dx, dy));
    if (dot(N, -P) < 0.0) N = -N;           // always face the camera


    vec3 upAxis = abs(N.y) < 0.99 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
    vec3 T = normalize(cross(upAxis, N));
    vec3 B = cross(N, T);

    int px = int(gl_FragCoord.x) & 3;
    int py = int(gl_FragCoord.y) & 3;
    float rnd  = (BAYER[py * 4 + px] + 0.5) / 16.0;
    float rnd2 = (BAYER[((py + 2) & 3) * 4 + ((px + 1) & 3)] + 0.5) / 16.0;


    float occlusion = 0.0;
    float b = bias * (1.0 + 0.03 * -P.z);   // depth precision drops with distance
    for (int i = 0; i < SAMPLES; ++i) {
        // Cosine-weighted direction in the hemisphere, rotated by a per-pixel random angle
        float h = (float(i) + 0.5) / float(SAMPLES);
        float phi = float(i) * 2.39996323 + rnd * 6.2831853;
        float sinT = sqrt(h);
        float cosT = sqrt(1.0 - h);
        vec3 dir = T * (sinT * cos(phi)) + B * (sinT * sin(phi)) + N * cosT;

        // Most samples stay close to the surface, a few reach the full radius
        float k = fract(float(i) * 0.6180339 + rnd2);
        float scale = mix(0.15, 1.0, k * k);
        vec3 S = P + dir * radius * scale;

        vec4 c = proj * vec4(S, 1.0);
        if (c.w <= 0.0) continue;
        vec2 suv = c.xy / c.w * 0.5 + 0.5;
        if (suv.x < 0.0 || suv.x > 1.0 || suv.y < 0.0 || suv.y > 1.0) continue;

        float sceneZ = viewPos(suv).z;
        float range = smoothstep(0.0, 1.0, radius / max(abs(P.z - sceneZ), 0.001));
        occlusion += (sceneZ >= S.z + b ? 1.0 : 0.0) * range;
    }

    float ao = pow(clamp(1.0 - occlusion / float(SAMPLES), 0.0, 1.0), power);
    ao = mix(ao, 1.0, smoothstep(fadeStart, fadeEnd, -P.z));   // fade out with distance
    fragColor = vec4(ao, -P.z, 0.0, 1.0);
}
