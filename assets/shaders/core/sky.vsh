#version 330 core

#include "../include/globals.glsl"

layout(location = 0) in vec3 aPosition;

void main() {
    vPosition = aPosition;
    gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
}
