#version 330 core

in vec3 vNormal;
in vec2 vUv;
in vec3 vWorldPos;

uniform sampler2D uAlbedo;
uniform int uHasTexture;
uniform vec3 uBaseColor;
uniform int uMode; // 0 = albedo, 1 = normals, 2 = uv

out vec4 FragColor;

vec3 checker(vec2 uv) {
    vec2 grid = abs(fract(uv * 8.0) - 0.5);
    float line = step(0.47, max(grid.x, grid.y));
    return mix(vec3(0.12, 0.14, 0.18), vec3(0.85, 0.90, 0.95), line);
}

void main() {
    if (uMode == 1) {
        vec3 normal = normalize(vNormal);
        FragColor = vec4(normal * 0.5 + 0.5, 1.0);
        return;
    }

    if (uMode == 2) {
        FragColor = vec4(checker(vUv), 1.0);
        return;
    }

    vec3 albedo = uBaseColor;
    if (uHasTexture != 0) {
        albedo *= texture(uAlbedo, vUv).rgb;
    }

    FragColor = vec4(pow(albedo, vec3(1.0 / 2.2)), 1.0);
}
