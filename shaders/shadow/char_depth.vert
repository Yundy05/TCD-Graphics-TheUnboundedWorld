#version 330 core

layout(location = 0) in vec3 vertexPosition;
layout(location = 3) in vec4 vertexJoints;
layout(location = 4) in vec4 vertexWeights;

uniform mat4 lightVP;
uniform mat4 model;

const int MAX_JOINTS = 128;
uniform mat4 jointMatrices[MAX_JOINTS];

void main() {
    ivec4 joints = ivec4(vertexJoints);
    mat4 skinMatrix =
        vertexWeights.x * jointMatrices[joints.x] +
        vertexWeights.y * jointMatrices[joints.y] +
        vertexWeights.z * jointMatrices[joints.z] +
        vertexWeights.w * jointMatrices[joints.w];
    gl_Position = lightVP * model * skinMatrix * vec4(vertexPosition, 1.0);
}
