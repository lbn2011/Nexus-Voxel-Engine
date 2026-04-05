#version 330 core

#include "../include/globals.glsl"

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;

void main() {
    vPosition = aPosition;
    vNormal = normalize(aNormal);
    vTexCoord = aTexCoord;
    vFragPos = vec3(uModel * vec4(aPosition, 1.0));
    gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
}
