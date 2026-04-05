#version 330 core

#include "../include/globals.glsl"

out vec4 FragColor;

void main() {
    // 简单的天空颜色渐变
    vec3 skyColor = mix(vec3(0.5, 0.7, 1.0), vec3(1.0), vPosition.y);
    FragColor = vec4(skyColor, 1.0);
}
