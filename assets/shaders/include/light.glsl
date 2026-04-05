#ifndef LIGHT_GLSL
#define LIGHT_GLSL

struct DirectionalLight {
    vec3 direction;
    vec3 color;
    float intensity;
};

struct PointLight {
    vec3 position;
    vec3 color;
    float intensity;
    float radius;
};

struct Material {
    vec3 diffuse;
    vec3 specular;
    float shininess;
    float alpha;
};

vec3 calculateDirectionalLight(DirectionalLight light, vec3 normal, vec3 viewDir, Material material) {
    vec3 lightDir = normalize(-light.direction);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    vec3 diffuse = light.color * diff * material.diffuse * light.intensity;
    vec3 specular = light.color * spec * material.specular * light.intensity;
    return diffuse + specular;
}

vec3 calculatePointLight(PointLight light, vec3 fragPos, vec3 normal, vec3 viewDir, Material material) {
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (1.0 + 0.14 * distance + 0.07 * distance * distance);
    vec3 diffuse = light.color * diff * material.diffuse * light.intensity * attenuation;
    vec3 specular = light.color * spec * material.specular * light.intensity * attenuation;
    return diffuse + specular;
}

vec3 calculateAmbientLight(vec3 ambientColor, Material material) {
    return ambientColor * material.diffuse;
}

#endif // LIGHT_GLSL
