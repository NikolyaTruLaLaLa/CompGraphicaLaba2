#version 330 core

const int MAX_LIGHTS = 8;

uniform int uLightCount;
uniform int uLightType[MAX_LIGHTS];
uniform vec3 uLightPosition[MAX_LIGHTS];
uniform vec3 uLightDirection[MAX_LIGHTS];
uniform vec3 uLightColor[MAX_LIGHTS];
uniform float uLightIntensity[MAX_LIGHTS];
uniform float uLightKc[MAX_LIGHTS];
uniform float uLightKl[MAX_LIGHTS];
uniform float uLightKq[MAX_LIGHTS];
uniform float uLightInnerCos[MAX_LIGHTS];
uniform float uLightOuterCos[MAX_LIGHTS];
uniform int uLightEnabled[MAX_LIGHTS];
uniform vec3 uAmbient;
uniform vec3 uCameraPos;

uniform sampler2D uAlbedo;
uniform int uHasAlbedo;
uniform vec3 uBaseColor;
uniform vec3 uEmissive;
uniform vec3 uSpecularColor;
uniform float uShininess;
uniform int uDebugMode;

in vec3 vNormal;
in vec2 vUv;
in vec3 vWorldPos;

out vec4 FragColor;

vec4 debugOutput(int mode, vec3 N, vec2 uv) {
    if (mode == 1) {
        return vec4(N * 0.5 + 0.5, 1.0);
    }

    vec2 grid = abs(fract(uv * 8.0) - 0.5);
    float line = step(0.47, max(grid.x, grid.y));
    return vec4(mix(vec3(0.10, 0.12, 0.16), vec3(0.85, 0.90, 0.95), line), 1.0);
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
        float attenuation = 1.0;
        float cone = 1.0;

        if (uLightType[i] == 0) {
            L = normalize(-uLightDirection[i]);
        } else {
            vec3 toLight = uLightPosition[i] - vWorldPos;
            float distance = length(toLight);
            L = toLight / max(distance, 1e-4);
            attenuation = 1.0 / max(uLightKc[i] + uLightKl[i] * distance +
                                    uLightKq[i] * distance * distance, 1e-4);

            if (uLightType[i] == 2) {
                float cosAngle = dot(-L, normalize(uLightDirection[i]));
                cone = smoothstep(uLightOuterCos[i], uLightInnerCos[i], cosAngle);
            }
        }

        vec3 radiance = uLightColor[i] * uLightIntensity[i] * attenuation * cone;
        float ndl = max(dot(N, L), 0.0);
        color += albedo * radiance * ndl;

        if (uLightType[i] != 0 && ndl > 0.0) {
            vec3 R = reflect(-L, N);
            float spec = pow(max(dot(R, V), 0.0), max(uShininess, 1.0));
            color += uSpecularColor * radiance * spec;
        }
    }

    color += albedo * uEmissive;

    color = max(color, vec3(0.0));
    color = color / (color + vec3(1.0));
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
