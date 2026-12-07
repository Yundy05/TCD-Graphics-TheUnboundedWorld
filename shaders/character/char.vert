#version 330 core

layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;
layout(location = 2) in vec2 vertexUV;
layout(location = 3) in vec4 vertexJoints;
layout(location = 4) in vec4 vertexWeights;

uniform mat4 VP;
uniform mat4 model;

const int MAX_JOINTS = 50;
uniform mat4 jointMatrices[MAX_JOINTS];

out vec3 worldPos;
out vec3 worldNormal;

void main() {
    ivec4 joints = ivec4(vertexJoints);

    // Linear blend skinning: blend the four influencing joint matrices by weight
    mat4 skinMatrix =
        vertexWeights.x * jointMatrices[joints.x] +
        vertexWeights.y * jointMatrices[joints.y] +
        vertexWeights.z * jointMatrices[joints.z] +
        vertexWeights.w * jointMatrices[joints.w];

    // Skin first, then place the character in the world
    mat4 world = model * skinMatrix;
    vec4 p = world * vec4(vertexPosition, 1.0);

    worldPos = p.xyz;
    worldNormal = transpose(inverse(mat3(world))) * vertexNormal;
    gl_Position = VP * p;
}
