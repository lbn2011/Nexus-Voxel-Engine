#ifndef MATRIX_GLSL
#define MATRIX_GLSL

mat3 transposeMat3(mat3 m) {
    return mat3(
        m[0][0], m[1][0], m[2][0],
        m[0][1], m[1][1], m[2][1],
        m[0][2], m[1][2], m[2][2]
    );
}

mat4 transposeMat4(mat4 m) {
    return mat4(
        m[0][0], m[1][0], m[2][0], m[3][0],
        m[0][1], m[1][1], m[2][1], m[3][1],
        m[0][2], m[1][2], m[2][2], m[3][2],
        m[0][3], m[1][3], m[2][3], m[3][3]
    );
}

mat3 inverseMat3(mat3 m) {
    float determinant = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - 
                       m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) + 
                       m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    
    float invDet = 1.0 / determinant;
    
    return mat3(
        (m[1][1] * m[2][2] - m[1][2] * m[2][1]) * invDet,
        (m[0][2] * m[2][1] - m[0][1] * m[2][2]) * invDet,
        (m[0][1] * m[1][2] - m[0][2] * m[1][1]) * invDet,
        (m[1][2] * m[2][0] - m[1][0] * m[2][2]) * invDet,
        (m[0][0] * m[2][2] - m[0][2] * m[2][0]) * invDet,
        (m[0][2] * m[1][0] - m[0][0] * m[1][2]) * invDet,
        (m[1][0] * m[2][1] - m[1][1] * m[2][0]) * invDet,
        (m[0][1] * m[2][0] - m[0][0] * m[2][1]) * invDet,
        (m[0][0] * m[1][1] - m[0][1] * m[1][0]) * invDet
    );
}

vec3 transformNormal(mat4 model, vec3 normal) {
    return normalize(mat3(model) * normal);
}

#endif // MATRIX_GLSL
