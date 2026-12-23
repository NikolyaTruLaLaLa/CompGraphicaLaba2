#version 330 core

#include "lighting.glsl"

in vec3 vNormal;
in vec2 vUv;
in vec3 vWorldPos;

uniform sampler2D uAlbedo;
uniform int uHasAlbedo;
uniform vec3 uBaseColor;
uniform vec3 uSpecularColor;
uniform float uShininess;
uniform vec3 uEmissive;
uniform int uDebugMode;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);

    if (uDebugMode != 0) {
        FragColor = debugOutput(uDebugMode, N, vUv);
        return;
    }

    vec3 albedo = uBaseColor;
    if (uHasAlbedo != 0) {
        albedo *= texture(uAlbedo, vUv).rgb;
    }

    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 color = albedo * uAmbient;

    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= uLightCount || uLightEnabled[i] == 0) {
            continue;
        }

        vec3 L;
        vec3 radiance = sampleLight(i, vWorldPos, L);
        float ndl = max(dot(N, L), 0.0);
        if (ndl <= 0.0) {
            continue;
        }

        color += radiance * albedo * ndl;

        vec3 R = reflect(-L, N);
        float specular = pow(max(dot(R, V), 0.0), max(uShininess, 1.0));
        color += radiance * uSpecularColor * specular;
    }

    color += albedo * uEmissive;

    color = max(color, vec3(0.0));
    color = color / (color + vec3(1.0)); // Reinhard, keeps highlights from clipping
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
