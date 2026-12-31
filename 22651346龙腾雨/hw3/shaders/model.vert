#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoords;
layout(location = 3) in vec3 aTangent;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat3 uNormalMatrix;

out vec3 vWorldPos;
out vec3 vNormal;
out vec2 vTexCoords;
out vec3 vTangent;

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vWorldPos = worldPos.xyz;
    // Transform normal using inverse-transpose of the model matrix: mat3((M^-1)^T) * N_local
    vNormal = normalize(uNormalMatrix * aNormal);
    vTexCoords = aTexCoords;
    vTangent = normalize(mat3(uModel) * aTangent);

    gl_Position = uProjection * uView * worldPos;
}
