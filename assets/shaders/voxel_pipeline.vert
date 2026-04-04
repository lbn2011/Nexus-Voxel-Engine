#version 450 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec3 aColor;

out vec3 fragPosition;
out vec3 fragNormal;
out vec2 fragUV;
out vec3 fragColor;

uniform mat4 uProjection;
uniform mat4 uView;
uniform mat4 uModel;

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    fragPosition = worldPos.xyz;
    fragNormal = aNormal;
    fragUV = aUV;
    fragColor = aColor;
    gl_Position = uProjection * uView * worldPos;
}
