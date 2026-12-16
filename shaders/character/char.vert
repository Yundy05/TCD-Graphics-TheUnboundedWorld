#version 330 core

layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;
layout(location = 2) in vec2 vertexUV;
layout(location = 3) in vec4 vertexJoints;
layout(location = 4) in vec4 vertexWeights;

out vec3 worldPos;
out vec3 worldNormal;
out vec3 regionColour;

uniform mat4 VP;
uniform mat4 model;
const int MAX_JOINTS = 50;
uniform mat4 jointMatrices[MAX_JOINTS];
uniform int jointRegion[MAX_JOINTS];   // 0 robe, 1 trousers, 2 skin, 3 sash, 4 boots

const vec3 PALETTE[5] = vec3[5](
    vec3(0.88, 0.88, 0.82),   // robe
    vec3(0.18, 0.22, 0.30),   // trousers
    vec3(0.86, 0.68, 0.55),   // skin
    vec3(0.78, 0.60, 0.20),   // sash
    vec3(0.12, 0.10, 0.10));  // boots

void main() {
    ivec4 joints = ivec4(vertexJoints);
    mat4 skinMatrix =
        vertexWeights.x * jointMatrices[joints.x] +
        vertexWeights.y * jointMatrices[joints.y] +
        vertexWeights.z * jointMatrices[joints.z] +
        vertexWeights.w * jointMatrices[joints.w];

    vec4 skinned = model * skinMatrix * vec4(vertexPosition, 1.0);
    gl_Position = VP * skinned;
    worldPos = skinned.xyz;
    worldNormal = normalize(mat3(model * skinMatrix) * vertexNormal);

    // blend the region colours by skin weight so joints fade into each other
    vec3 c = vec3(0.0);
    for (int i = 0; i < 4; ++i)
        c += vertexWeights[i] * PALETTE[jointRegion[joints[i]]];
    regionColour = c;
}
