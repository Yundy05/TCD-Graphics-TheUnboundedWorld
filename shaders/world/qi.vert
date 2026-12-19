#version 330 core

layout(location = 0) in vec4 seed;   // four random numbers (0..1) per particle

uniform mat4 VP;
uniform vec3 cameraPos;
uniform vec3 centre;        // the player: the qi field follows him
uniform float time;
uniform float box;          // width of the field around the player
uniform float nightness;    // 0 day, 1 night
uniform float pixelScale;   // turns a world size into pixels
uniform float fogStart;
uniform float fogEnd;


out vec3 tint;
out float alpha;

void main() {
    const float H = 170.0;  // height of the field above the player's feet

    // A fixed spot in a world-anchored lattice, swaying gently. Wrapping keeps the density
    // constant around the player without anything visibly popping.
    vec2 cell = seed.xz * box;
    vec2 sway = vec2(sin(time * 0.4 + seed.w * 31.0), cos(time * 0.33 + seed.w * 17.0)) * 14.0;
    vec2 xz = mod(cell + sway - centre.xz + 0.5 * box, box) - 0.5 * box;

    float rise = mod(seed.y * H + time * (4.0 + 9.0 * seed.w), H);
    vec3 world = vec3(centre.x + xz.x, -20.0 + rise, centre.z + xz.y);

    float dist = length(world - cameraPos);
    gl_Position = VP * vec4(world, 1.0);
    gl_PointSize = clamp((2.2 + 3.0 * seed.w) * pixelScale / max(dist, 1.0), 2.0, 48.0);

    float twinkle = 0.55 + 0.45 * sin(time * (2.0 + 3.0 * seed.w) + seed.z * 50.0);
    float fadeEdge = 1.0 - smoothstep(0.42 * box, 0.5 * box, length(xz));
    float fadeY = smoothstep(0.0, 25.0, rise) * (1.0 - smoothstep(H - 45.0, H, rise));
    
    // Fade out with the fog
    float ft = clamp((length(world - centre) - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
    float fogFade = 1.0 - mix(1.0 - exp(-4.0 * ft * ft), 1.0, smoothstep(0.8, 1.0, ft));

    // subtle by day, brighter at night
    alpha = twinkle * fadeEdge * fadeY * fogFade * mix(0.35, 1.0, nightness); 

    tint = mix(vec3(0.45, 1.0, 0.85), vec3(1.0, 0.80, 0.35), step(0.72, seed.w)); // mostly jade, some gold
}
