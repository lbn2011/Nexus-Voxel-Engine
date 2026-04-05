#version 330 core

#include "../include/globals.glsl"

out vec4 FragColor;

void main() {
    // 简单的漫反射光照计算
    vec3 normal = normalize(vNormal);
    vec3 lightDir = normalize(-uLightDir);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 diffuse = uLightColor * diff;
    
    // 环境光
    vec3 ambient = uLightColor * 0.5;
    
    // 最终颜色
    vec3 result = ambient + diffuse;
    FragColor = vec4(result, 1.0);
}
