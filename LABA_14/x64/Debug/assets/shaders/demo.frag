#version 330 core

in vec3 vNormal;
in vec2 vUv;

uniform sampler2D uAlbedo;
uniform vec3 uTint;
uniform vec3 uLightDir; // direction the light travels

out vec4 FragColor;

void main() {
    vec3 albedo = texture(uAlbedo, vUv).rgb * uTint;
    float ndl = max(dot(normalize(vNormal), -normalize(uLightDir)), 0.0);
    vec3 color = albedo * (0.24 + 1.05 * ndl);
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
