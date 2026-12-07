#version 330 core

in vec3 worldPos;

out vec4 finalColor;

uniform vec3 cameraPos;
uniform vec3 fogColor;
uniform float tileSize;
uniform float fogStart;
uniform float fogEnd;

void main() {
    // Checker pattern computed from world position, so it stays fixed in the world
    vec2 cell = floor(worldPos.xz / tileSize);
    float checker = mod(cell.x + cell.y, 2.0);

    vec3 colourA = vec3(0.30, 0.45, 0.38);   // darker jade
    vec3 colourB = vec3(0.40, 0.57, 0.48);   // lighter jade
    vec3 colour = mix(colourA, colourB, checker);

    // Thin grid lines; fwidth keeps their thickness constant on screen
    vec2 uv = worldPos.xz / tileSize;
    vec2 grid = abs(fract(uv - 0.5) - 0.5) / fwidth(uv);
    float line = 1.0 - min(min(grid.x, grid.y), 1.0);
    colour = mix(colour, vec3(0.85, 0.90, 0.85), line * 0.35);

    // Distance fog toward the sky colour
    float dist = length(worldPos - cameraPos);
    float fog = clamp((dist - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
    colour = mix(colour, fogColor, fog);

    finalColor = vec4(colour, 1.0);
}
