#version 330 core

uniform sampler2D uTexture;
uniform vec2 uResolution;

out vec4 FragColor;

vec4 boxBlur(sampler2D tex, vec2 uv, vec2 resolution, float radius) {
    vec4 color = vec4(0.0);
    float total = 0.0;
    
    for (float x = -radius; x <= radius; x++) {
        for (float y = -radius; y <= radius; y++) {
            vec2 offset = vec2(x, y) / resolution;
            color += texture(tex, uv + offset);
            total += 1.0;
        }
    }
    
    return color / total;
}

void main() {
    vec2 uv = gl_FragCoord.xy / uResolution;
    vec4 color = boxBlur(uTexture, uv, uResolution, 2.0);
    FragColor = color;
}
