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

float toonBand(float ndl) {
    float band = smoothstep(0.20, 0.26, ndl) * 0.35;
    band += smoothstep(0.52, 0.58, ndl) * 0.35;
    band += smoothstep(0.82, 0.88, ndl) * 0.30;
    return band;
}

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
        color += radiance * albedo * toonBand(ndl);

        // A single stepped highlight keeps the toon look but still shows gloss.
        vec3 R = reflect(-L, N);
        float specular = pow(max(dot(R, V), 0.0), max(uShininess, 1.0));
        color += radiance * uSpecularColor * 0.25 * step(0.55, specular);
    }

    color += albedo * uEmissive;

    color = max(color, vec3(0.0));
    color = color / (color + vec3(1.0));
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
