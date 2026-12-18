#version 330 core

in vec2 uv;
layout(location = 0) out vec4 outPool;     // pool colour + mask in alpha
layout(location = 1) out vec4 outShadow;   // r = shadow, g = distance to camera

uniform sampler2D depthTex;
uniform sampler2D primTex;     // 4 texels per primitive, one primitive per row
uniform sampler2D cellTex;     // one row per grid cell, list of prim ids ended by -1
uniform sampler2D mirrorTex;   // bot drawn upside down under the water
uniform mat4 invViewProj;
uniform vec3 cameraPos;
uniform vec3 toSun;            // points at the sun
uniform float sunRadius;       // sun disc size in radians, bigger = softer shadows
uniform vec2 gridOrigin;
uniform float cellSize;
uniform int gridSize;
uniform int cellCapacity;
uniform vec4 botInfo;          // xyz feet, w height (0 if no bot)
uniform vec2 texel;
uniform float time;
uniform vec3 fogColor;
uniform float fogStart;
uniform float fogEnd;
uniform float mistDensity;
uniform float mistFalloff;

const float CHUNK = 400.0;
const float POOL_CHANCE = 0.3;

// sky colours follow the time of day: the horizon equals the fog colour, the zenith is derived from it
#define HORIZON fogColor
#define ZENITH (fogColor * vec3(0.42, 0.625, 0.99))


// 4x4 ordered pattern, gives each pixel a different slice of the sun disc
const float BAYER[16] = float[16](
     0.0,  8.0,  2.0, 10.0,
    12.0,  4.0, 14.0,  6.0,
     3.0, 11.0,  1.0,  9.0,
    15.0,  7.0, 13.0,  5.0);

// rough bot body for shadows, as fractions of his height
const float BOT_Y[5] = float[5](0.10, 0.28, 0.48, 0.66, 0.90);
const float BOT_R[5] = float[5](0.09, 0.11, 0.14, 0.15, 0.10);

bool gUseBot = false;   // off for reflections, the mirror texture covers those

float safeInv(float x) { return 1.0 / (abs(x) < 1e-6 ? 1e-6 : x); }

uint hashU(uvec2 v) {
    uint h = v.x * 374761393u + v.y * 668265263u;
    h = (h ^ (h >> 13u)) * 1274126177u;
    return h ^ (h >> 16u);
}

float rnd(uint h, uint salt) { return float(hashU(uvec2(h, salt)) & 0xFFFFu) / 65536.0; }

vec3 worldPos(vec2 p) {
    float d = texture(depthTex, p).r;
    vec4 w = invViewProj * vec4(p * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
    return w.xyz / w.w;
}

// only counts hits from outside. if the ray starts inside a shape we skip it,
// which also stops the tessellated meshes from shadowing themselves
float hitPrimitive(int id, vec3 ro, vec3 rd, float tmin, float tmax, out vec3 n) {
    n = vec3(0.0, 1.0, 0.0);

    // bounding sphere first, most rays miss
    vec4 bs = texelFetch(primTex, ivec2(3, id), 0);
    vec3 oc = ro - bs.xyz;
    float bq = dot(oc, rd);
    float cq = dot(oc, oc) - bs.w * bs.w;
    float disc = bq * bq - cq;
    if (disc < 0.0) return -1.0;
    float sq = sqrt(disc);
    if (-bq + sq < tmin || -bq - sq > tmax) return -1.0;

    vec4 a0 = texelFetch(primTex, ivec2(0, id), 0);   // base xyz, type
    vec4 a1 = texelFetch(primTex, ivec2(1, id), 0);   // size xyz, yaw
    float cs = cos(a1.w), sn = sin(a1.w);

    // move the ray into the shape's own frame (only yaw to undo)
    vec3 o = ro - a0.xyz;
    o = vec3(o.x * cs - o.z * sn, o.y, o.x * sn + o.z * cs);
    vec3 d = vec3(rd.x * cs - rd.z * sn, rd.y, rd.x * sn + rd.z * cs);
    int type = int(a0.w + 0.5);
    vec3 nl;
    float t;

    if (type == 0) {
        // box, x/z centred on the base, y from 0 up
        vec3 hs = a1.xyz * 0.5;
        vec3 oo = o - vec3(0.0, hs.y, 0.0);
        vec3 inv = vec3(safeInv(d.x), safeInv(d.y), safeInv(d.z));
        vec3 t0 = (-hs - oo) * inv;
        vec3 t1 = (hs - oo) * inv;
        vec3 tn = min(t0, t1);
        vec3 tf = max(t0, t1);
        float tNear = max(max(tn.x, tn.y), tn.z);
        float tFar = min(min(tf.x, tf.y), tf.z);
        if (tNear > tFar || tNear <= tmin || tNear >= tmax) return -1.0;
        t = tNear;
        nl = -sign(d) * step(tn.yzx, tn.xyz) * step(tn.zxy, tn.xyz);
    } else {
        // cone, base radius R at y = 0 and the tip at y = h.
        // type 2 hangs down, so just flip y and treat it the same
        float R = a1.x * 0.5;
        float h = a1.y;
        if (type == 2) { o.y = -o.y; d.y = -d.y; }
        float k2 = (R / h) * (R / h);
        float e = h - o.y;
        float A = d.x * d.x + d.z * d.z - k2 * d.y * d.y;
        float B = o.x * d.x + o.z * d.z + k2 * e * d.y;
        float C = o.x * o.x + o.z * o.z - k2 * e * e;
        if (C < 0.0 && o.y >= 0.0 && o.y <= h) return -1.0;   // inside the cone, skip it

        t = 1e30;
        nl = vec3(0.0, 1.0, 0.0);
        if (abs(A) > 1e-8) {
            float D = B * B - A * C;
            if (D >= 0.0) {
                float sd = sqrt(D);
                float ta = (-B - sd) / A;
                float tb = (-B + sd) / A;
                float t1 = min(ta, tb);
                float t2 = max(ta, tb);
                if (t1 > tmin && t1 < tmax) {
                    float y = o.y + t1 * d.y;
                    if (y >= 0.0 && y <= h) {
                        t = t1;
                        vec3 p = o + t1 * d;
                        nl = normalize(vec3(p.x, k2 * (h - p.y), p.z));
                    }
                }
                if (t > 1e29 && t2 > tmin && t2 < tmax) {
                    float y = o.y + t2 * d.y;
                    if (y >= 0.0 && y <= h) {
                        t = t2;
                        vec3 p = o + t2 * d;
                        nl = normalize(vec3(p.x, k2 * (h - p.y), p.z));
                    }
                }
            }
        }
        // base disc
        if (abs(d.y) > 1e-6) {
            float tc = -o.y / d.y;
            if (tc > tmin && tc < min(t, tmax)) {
                vec3 p = o + tc * d;
                if (p.x * p.x + p.z * p.z <= R * R) { t = tc; nl = vec3(0.0, -1.0, 0.0); }
            }
        }
        if (t > 1e29) return -1.0;
        if (type == 2) nl.y = -nl.y;
    }

    // normal back to world space
    n = vec3(nl.x * cs + nl.z * sn, nl.y, -nl.x * sn + nl.z * cs);
    return t;
}

float hitBot(vec3 ro, vec3 rd, float tmin, float tmax, out vec3 n) {
    n = vec3(0.0, 1.0, 0.0);
    float best = -1.0;
    if (!gUseBot || botInfo.w <= 0.0) return best;
    for (int i = 0; i < 5; ++i) {
        vec3 c = botInfo.xyz + vec3(0.0, BOT_Y[i] * botInfo.w, 0.0);
        float r = BOT_R[i] * botInfo.w;
        vec3 oc = ro - c;
        float b = dot(oc, rd);
        float disc = b * b - (dot(oc, oc) - r * r);
        if (disc < 0.0) continue;
        float t = -b - sqrt(disc);
        if (t > tmin && t < tmax && (best < 0.0 || t < best)) {
            best = t;
            n = normalize(ro + rd * t - c);
        }
    }
    return best;
}

// steps through the grid cell by cell along the ray (2D DDA on x/z).
// anyHit stops at the first thing it finds, which is all a shadow ray needs
float traceScene(vec3 ro, vec3 rd, float tmin, float tmax, bool anyHit, out vec3 hitN, out vec3 hitCol) {
    float best = tmax;
    bool found = false;
    hitN = vec3(0.0, 1.0, 0.0);
    hitCol = vec3(0.0);

    vec3 bn;
    float tb = hitBot(ro, rd, tmin, best, bn);
    if (tb > 0.0) {
        if (anyHit) return tb;
        best = tb; found = true; hitN = bn; hitCol = vec3(0.75, 0.76, 0.74);
    }

    vec2 p = ro.xz - gridOrigin;
    ivec2 cell = ivec2(floor(p / cellSize));
    if (cell.x < 0 || cell.y < 0 || cell.x >= gridSize || cell.y >= gridSize)
        return found ? best : -1.0;

    vec2 dxz = rd.xz;
    ivec2 stepc = ivec2(dxz.x > 0.0 ? 1 : -1, dxz.y > 0.0 ? 1 : -1);
    vec2 invd = vec2(safeInv(dxz.x), safeInv(dxz.y));
    vec2 nextB = (vec2(cell) + vec2(dxz.x > 0.0 ? 1.0 : 0.0, dxz.y > 0.0 ? 1.0 : 0.0)) * cellSize;
    vec2 tMaxV = (nextB - p) * invd;
    vec2 tDelta = abs(cellSize * invd);

    for (int it = 0; it < 48; ++it) {
        int cellIndex = cell.y * gridSize + cell.x;
        for (int j = 0; j < cellCapacity; ++j) {
            int id = int(texelFetch(cellTex, ivec2(j, cellIndex), 0).r);
            if (id < 0) break;
            vec3 hn;
            float t = hitPrimitive(id, ro, rd, tmin, best, hn);
            if (t > 0.0) {
                if (anyHit) return t;
                best = t; found = true; hitN = hn;
                hitCol = texelFetch(primTex, ivec2(2, id), 0).rgb;
            }
        }
        float tExit = min(tMaxV.x, tMaxV.y);
        if (found && best <= tExit) break;   // closest hit is inside this cell, done
        if (tExit > tmax) break;
        if (tMaxV.x < tMaxV.y) { cell.x += stepc.x; tMaxV.x += tDelta.x; }
        else                   { cell.y += stepc.y; tMaxV.y += tDelta.y; }
        if (cell.x < 0 || cell.y < 0 || cell.x >= gridSize || cell.y >= gridSize) break;
    }
    return found ? best : -1.0;
}

// one pool per chunk at most, picked by hashing the chunk coords.
// chunk (0,0) always gets one so there's something to see at the start
float poolMask(vec2 xz, out float rim) {
    rim = 0.0;
    ivec2 c = ivec2(floor(xz / CHUNK));
    uint h = hashU(uvec2(c));
    bool forced = (c.x == 0 && c.y == 0);
    if (!forced && rnd(h, 0u) > POOL_CHANCE) return 0.0;

    vec2 centre = (vec2(c) + 0.5) * CHUNK + (vec2(rnd(h, 1u), rnd(h, 2u)) - 0.5) * 160.0;
    float radius = 55.0 + 45.0 * rnd(h, 3u);
    if (forced) { centre = vec2(150.0, 170.0); radius = 75.0; }

    // wobble the radius with the angle so it isn't a perfect circle
    vec2 q = xz - centre;
    float ang = atan(q.y, q.x);
    float rr = radius * (1.0 + 0.10 * sin(3.0 * ang + rnd(h, 4u) * 6.2831853)
                             + 0.05 * sin(5.0 * ang + rnd(h, 5u) * 6.2831853));
    float len = length(q);
    rim = smoothstep(rr - 14.0, rr, len);
    return 1.0 - smoothstep(rr - 3.0, rr, len);
}

vec3 skyColor(vec3 r) {
    float up = clamp(r.y, 0.0, 1.0);
    vec3 sky = mix(HORIZON, ZENITH, pow(up, 0.5));
    float s = max(dot(r, toSun), 0.0);
    return sky + vec3(1.0, 0.95, 0.80) * (pow(s, 600.0) * 6.0 + pow(s, 12.0) * 0.15);
}

float fogAmount(float dist) { return clamp((dist - fogStart) / (fogEnd - fogStart), 0.0, 1.0); }

// 1 = the ground here is clearly visible, 0 = fully hidden by fog or mist.
float fogVisibility(vec3 P) {
    vec3 fromPlayer = P - botInfo.xyz;
    float pd = length(fromPlayer);

    float ft = clamp((pd - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
    float fdist = 1.0 - exp(-4.0 * ft * ft);
    fdist = mix(fdist, 1.0, smoothstep(0.8, 1.0, ft));

    float tt = mistFalloff * fromPlayer.y;
    float mf = abs(tt) > 1e-4 ? (1.0 - exp(-tt)) / tt : 1.0;
    float fmist = 1.0 - exp(-mistDensity * exp(-mistFalloff * botInfo.y) * pd * mf);

    return (1.0 - fdist) * (1.0 - fmist);
}


void main() {
    outPool = vec4(0.0);
    float d = texture(depthTex, uv).r;
    if (d >= 0.99999) {   // sky
        outShadow = vec4(1.0, 100000.0, 0.0, 1.0);
        return;
    }

    vec3 P = worldPos(uv);
    float dist = length(P - cameraPos);

    // normal from the depth neighbours, 2px apart so depth steps don't show up
    vec3 Pr = worldPos(uv + vec2(2.0 * texel.x, 0.0));
    vec3 Pl = worldPos(uv - vec2(2.0 * texel.x, 0.0));
    vec3 Pu = worldPos(uv + vec2(0.0, 2.0 * texel.y));
    vec3 Pd = worldPos(uv - vec2(0.0, 2.0 * texel.y));
    vec3 dx = abs(length(Pr - cameraPos) - dist) < abs(dist - length(Pl - cameraPos)) ? Pr - P : P - Pl;
    vec3 dy = abs(length(Pu - cameraPos) - dist) < abs(dist - length(Pd - cameraPos)) ? Pu - P : P - Pd;
    vec3 N = normalize(cross(dx, dy));
    if (dot(N, cameraPos - P) < 0.0) N = -N;

    // soft shadow, 4 rays aimed at different points on the sun disc.
    // the blur pass afterwards averages the 4x4 pattern out
    float ndl = dot(N, toSun);
    float shadow = 1.0;
    if (ndl > 0.0) {
        vec3 upAxis = abs(toSun.y) < 0.99 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
        vec3 T = normalize(cross(upAxis, toSun));
        vec3 B = cross(toSun, T);
        int px = int(gl_FragCoord.x) & 3;
        int py = int(gl_FragCoord.y) & 3;
        int pattern = int(BAYER[py * 4 + px]);
        float tMin = 3.0 + 0.004 * dist;
        vec3 origin = P + N * (0.5 + 0.002 * dist);
        float lit = 0.0;
        for (int k = 0; k < 4; ++k) {
            int idx = pattern + 16 * k;
            float r = sqrt((float(idx) + 0.5) / 64.0) * sunRadius;
            float a = float(idx) * 2.39996323;   // golden angle spiral over the disc
            vec3 dir = normalize(toSun + (T * cos(a) + B * sin(a)) * r);
            vec3 hn, hc;
            if (traceScene(origin, dir, tMin, 450.0, true, hn, hc) < 0.0)
                lit += 0.25;
        }
        shadow = lit;
    }
    // surfaces facing away from the sun are already dark, don't darken them twice
    float weight = clamp(ndl * 2.0, 0.0, 1.0);
    outShadow = vec4(1.0 - (1.0 - shadow) * weight * fogVisibility(P), dist, 0.0, 1.0);


    // pool reflection, only for ground pixels inside a pool
    if (P.y < 1.0 + 0.002 * dist) {
        float rim;
        float mask = poolMask(P.xz, rim);
        if (mask > 0.001) {
            vec3 V = normalize(P - cameraPos);
            vec2 rip = 0.025 * vec2(sin(P.x * 0.45 + time * 1.2) + sin(P.z * 0.9 - time * 0.8),
                                    cos(P.z * 0.5 + time * 1.0) + cos(P.x * 0.8 + time * 0.7));
            vec3 n = normalize(vec3(rip.x, 1.0, rip.y));
            vec3 R = reflect(V, n);
            R.y = max(R.y, 0.02);   // never reflect downward

            vec3 hn, hc;
            float t = traceScene(P + vec3(0.0, 0.3, 0.0), R, 0.5, 900.0, false, hn, hc);

            vec3 refl;
            if (t > 0.0) {
                vec3 hit = P + R * t;
                float diff = max(dot(hn, toSun), 0.0);
                refl = hc * (0.35 + 0.65 * diff);
                refl = mix(refl, fogColor, fogAmount(length(hit - cameraPos)));
            } else {
                refl = skyColor(R);
            }

            // real bot from the mirror buffer, nudged by the ripples
            vec4 bm = texture(mirrorTex, uv + rip * 0.06);
            refl = mix(refl, bm.rgb, bm.a);

            float fres = 0.04 + 0.96 * pow(1.0 - max(dot(-V, n), 0.0), 5.0);
            vec3 water = vec3(0.04, 0.17, 0.20);
            vec3 col = mix(water, refl, 0.25 + 0.75 * fres);
            col *= mix(1.0, 0.7, rim);   // darker toward the shore
            col = mix(col, fogColor, fogAmount(dist));
            outPool = vec4(col, mask * fogVisibility(P));
        }
    }
}
