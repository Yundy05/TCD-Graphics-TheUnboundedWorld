#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D scene;
uniform vec2 texel;       // 1.0 / size of the source texture
uniform float threshold;
uniform float knee;       // width of the smooth transition above the threshold

void main() {
    // Four bilinear taps = a 4x4 box filter, which reduces flicker on small bright spots
    vec3 c = 0.25 * (texture(scene, uv + texel * vec2(-1.0, -1.0)).rgb +
                     texture(scene, uv + texel * vec2( 1.0, -1.0)).rgb +
                     texture(scene, uv + texel * vec2(-1.0,  1.0)).rgb +
                     texture(scene, uv + texel * vec2( 1.0,  1.0)).rgb);
    float brightness = max(c.r, max(c.g, c.b));
    float w = smoothstep(threshold, threshold + knee, brightness);
    fragColor = vec4(c * w, 1.0);
}
