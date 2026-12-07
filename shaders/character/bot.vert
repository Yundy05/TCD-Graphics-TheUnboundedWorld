#version 330 core

// Input
layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;
layout(location = 2) in vec2 vertexUV;
layout(location = 3) in vec4 vertexJoints;
layout(location = 4) in vec4 vertexWeights;

// Output data, to be interpolated for each fragment
out vec3 worldPosition;
out vec3 worldNormal;

uniform mat4 MVP;
const int MAX_JOINTS = 50;
uniform mat4 jointMatrices[MAX_JOINTS];

void main() {
    ivec4 joints = ivec4(vertexJoints);

    mat4 skinMatrix = 
        vertexWeights.x * jointMatrices[joints.x] +
        vertexWeights.y * jointMatrices[joints.y] + 
        vertexWeights.z * jointMatrices[joints.z] + 
        vertexWeights.w * jointMatrices[joints.w];

    vec4 skinnedPosition = skinMatrix * vec4(vertexPosition, 1.0);

    // Transform vertex
    gl_Position =  MVP * skinnedPosition;

    // World-space geometry 
    worldPosition = skinnedPosition.xyz;
    worldNormal = normalize(transpose(inverse(mat3(skinMatrix))) * vertexNormal);
}
