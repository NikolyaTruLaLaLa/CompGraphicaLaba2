#version 330 core

#include "lighting.glsl"

in vec3 vNormal;
in vec2 vUv;
in vec3 vWorldPos;

uniform sampler2D uAlbedo;
uniform int uHasAlbedo;
uniform vec3 uBaseColor;
uniform vec3 uEmissive;
uniform vec3 uRimColor;
uniform float uRimPower;
uniform float uRimStrength;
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
    float lit = 0.0;

    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= uLightCount || uLightEnabled[i] == 0) {
            continue;
        }

        vec3 L;
        vec3 radiance = sampleLight(i, vWorldPos, L);
        float ndl = max(dot(N, L), 0.0);
        color += radiance * albedo * ndl;
        lit += dot(radiance, vec3(0.3333)) * ndl;
    }

    float fresnel = pow(1.0 - max(dot(N, V), 0.0), max(uRimPower, 0.1));
    color += uRimColor * fresnel * uRimStrength * (0.35 + 0.65 * clamp(lit, 0.0, 1.0));
    color += albedo * uEmissive;

    color = max(color, vec3(0.0));
    color = color / (color + vec3(1.0));
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
