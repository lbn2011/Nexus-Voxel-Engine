#version 330 core

uniform sampler2D uTexture;
uniform vec2 uResolution;

out vec4 FragColor;

vec4 colorConvolve(sampler2D tex, vec2 uv, vec2 resolution, float strength) {
    vec4 color = vec4(0.0);
    
    // 高斯模糊核
    float kernel[9] = float[9](
        1.0, 2.0, 1.0,
        2.0, 4.0, 2.0,
        1.0, 2.0, 1.0
    );
    
    float total = 16.0;
    
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            vec2 offset = vec2(x, y) / resolution * strength;
            color += texture(tex, uv + offset) * kernel[(x + 1) * 3 + (y + 1)];
        }
    }
    
    return color / total;
}

void main() {
    vec2 uv = gl_FragCoord.xy / uResolution;
    vec4 color = colorConvolve(uTexture, uv, uResolution, 1.5);
    FragColor = color;
}
