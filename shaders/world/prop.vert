#version 330 core

layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;

uniform mat4 VP;
uniform mat4 model;

out vec3 worldPos;
out vec3 worldNormal;

void main() {
    vec4 world = model * vec4(vertexPosition, 1.0);
    worldPos = world.xyz;
    worldNormal = transpose(inverse(mat3(model))) * vertexNormal;
    gl_Position = VP * world;
}
