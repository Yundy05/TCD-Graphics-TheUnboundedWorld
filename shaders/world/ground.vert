#version 330 core

layout(location = 0) in vec3 vertexPosition; 

uniform mat4 VP;
uniform vec3 centre; 
uniform float halfSize;

out vec3 worldPos;

void main(){
    worldPos = vec3(centre.x + vertexPosition.x * halfSize, 0.0, 
                    centre.z + vertexPosition.z * halfSize);

    gl_Position = VP * vec4(worldPos, 1.0);
}