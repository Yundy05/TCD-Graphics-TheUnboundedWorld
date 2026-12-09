#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D aoTex;
uniform vec2 texel;

void main() {
    vec2 centre = texture(aoTex, uv).rg;
    float tolerance = 0.02 * centre.g + 2.0;   // how much depth difference still counts as "same surface"

    float sum = 0.0, weightSum = 0.0;
    for (int y = -2; y <= 1; ++y) {
        for (int x = -2; x <= 1; ++x) {
            vec2 s = texture(aoTex, uv + vec2(x, y) * texel).rg;
            float w = max(0.0, 1.0 - abs(s.g - centre.g) / tolerance);
            sum += s.r * w;
            weightSum += w;
        }
    }
    fragColor = vec4(sum / weightSum, centre.g, 0.0, 1.0);
}
