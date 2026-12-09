#version 330 core

in vec2 uv;
out vec4 fragColor;

uniform sampler2D image;
uniform vec2 direction;   // (1/width, 0) for horizontal, (0, 1/height) for vertical

const int RADIUS = 10;

void main() {
    float sigma = float(RADIUS) * 0.5;
    vec3 sum = vec3(0.0);
    float weightSum = 0.0;
    for (int i = -RADIUS; i <= RADIUS; ++i) {
        float w = exp(-0.5 * float(i * i) / (sigma * sigma));
        sum += texture(image, uv + direction * float(i)).rgb * w;
        weightSum += w;
    }
    fragColor = vec4(sum / weightSum, 1.0);
}
