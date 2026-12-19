#version 330 core

in vec3 tint;
in float alpha;

out vec4 finalColor;

void main() {
    vec2 q = gl_PointCoord * 2.0 - 1.0;
    float r2 = dot(q, q);
    if (r2 > 1.0) discard;

    float core = exp(-r2 * 6.0);              // soft round glow
    finalColor = vec4(tint * 3.0, core * alpha); // above 1.0, so bloom makes it shine
}
