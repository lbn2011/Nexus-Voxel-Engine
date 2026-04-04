#version 450 core

in vec3 fragPosition;
in vec3 fragNormal;
in vec2 fragUV;
in vec3 fragColor;
out vec4 FragColor;

uniform vec3 uLightDir;
uniform vec3 uLightColor;

void main() {
    float ambient = 0.4;
    float diff = max(dot(normalize(fragNormal), normalize(uLightDir)), 0.0);
    vec3 lighting = (ambient + diff * 0.6) * uLightColor;
    FragColor = vec4(fragColor * lighting, 1.0);
}
