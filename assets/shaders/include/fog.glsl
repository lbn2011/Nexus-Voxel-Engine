#ifndef FOG_GLSL
#define FOG_GLSL

struct Fog {
    vec3 color;
    float density;
    float start;
    float end;
    float exponent;
};

float calculateFogFactorLinear(Fog fog, float distance) {
    if (distance <= fog.start) {
        return 0.0;
    }
    if (distance >= fog.end) {
        return 1.0;
    }
    return (distance - fog.start) / (fog.end - fog.start);
}

float calculateFogFactorExponential(Fog fog, float distance) {
    return 1.0 - exp(-fog.density * distance);
}

float calculateFogFactorExponentialSquared(Fog fog, float distance) {
    return 1.0 - exp(-pow(fog.density * distance, 2.0));
}

vec3 applyFog(Fog fog, vec3 color, float distance, float fogType) {
    float fogFactor = 0.0;
    if (fogType == 0.0) {
        // Linear fog
        fogFactor = calculateFogFactorLinear(fog, distance);
    } else if (fogType == 1.0) {
        // Exponential fog
        fogFactor = calculateFogFactorExponential(fog, distance);
    } else if (fogType == 2.0) {
        // Exponential squared fog
        fogFactor = calculateFogFactorExponentialSquared(fog, distance);
    }
    fogFactor = clamp(fogFactor, 0.0, 1.0);
    return mix(color, fog.color, fogFactor);
}

#endif // FOG_GLSL
