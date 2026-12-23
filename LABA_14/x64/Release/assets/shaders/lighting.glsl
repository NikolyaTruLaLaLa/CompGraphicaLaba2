// Shared lighting inputs and helpers. Included by phong.frag, toon.frag, rim.frag.

const int MAX_LIGHTS = 8;

uniform int uLightCount;
uniform int uLightType[MAX_LIGHTS];        // 0 directional, 1 point, 2 spot
uniform vec3 uLightPosition[MAX_LIGHTS];
uniform vec3 uLightDirection[MAX_LIGHTS];  // direction the light travels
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

// Returns the radiance that reaches P and the direction from P towards the light.
vec3 sampleLight(int index, vec3 P, out vec3 L) {
    float attenuation = 1.0;
    float cone = 1.0;

    if (uLightType[index] == 0) {
        L = -normalize(uLightDirection[index]);
    } else {
        vec3 toLight = uLightPosition[index] - P;
        float distance = max(length(toLight), 1e-4);
        L = toLight / distance;
        attenuation = 1.0 / max(uLightKc[index] + uLightKl[index] * distance +
                                uLightKq[index] * distance * distance, 1e-4);

        if (uLightType[index] == 2) {
            float cosAngle = dot(-L, normalize(uLightDirection[index]));
            cone = smoothstep(uLightOuterCos[index], uLightInnerCos[index], cosAngle);
        }
    }

    return uLightColor[index] * uLightIntensity[index] * attenuation * cone;
}

vec4 debugOutput(int mode, vec3 N, vec2 uv) {
    if (mode == 1) {
        return vec4(N * 0.5 + 0.5, 1.0);
    }

    vec2 grid = abs(fract(uv * 8.0) - 0.5);
    float line = step(0.47, max(grid.x, grid.y));
    return vec4(mix(vec3(0.10, 0.12, 0.16), vec3(0.85, 0.90, 0.95), line), 1.0);
}
