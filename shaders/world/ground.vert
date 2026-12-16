#version 330 core

layout(location = 0) in vec3 vertexPosition;

uniform mat4 VP;

out vec3 worldPos;

void main()
{
    worldPos = vertexPosition;
    gl_Position = VP * vec4(worldPos, 1.0);
}
