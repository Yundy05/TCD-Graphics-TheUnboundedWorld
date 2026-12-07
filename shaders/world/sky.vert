#version 330 core

out vec2 ndc;

void main() {
    // Vertices (-1,-1), (3,-1), (-1,3): one triangle that covers the whole screen
    vec2 pos = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    ndc = pos * 2.0 - 1.0;
    gl_Position = vec4(ndc, 1.0, 1.0);
}
