#version 330 core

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

uniform sampler2D uAlbedo;
uniform int uHasAlbedo;
uniform vec3 uBaseColor;
uniform vec3 uEmissive;
uniform vec3 uSpecularColor;
uniform float uShininess;
uniform int uDebugMode;
uniform int uLightingModel;                // 0 Phong, 1 Toon, 2 Rim

in vec3 vNormal;
in vec2 vUv;
in vec3 vWorldPos;

out vec4 FragColor;

struct LightSample {
    vec3 direction;  // from the surface towards the light
    vec3 radiance;   // color * intensity * attenuation * cone
};

// Shared for all lighting models: direction to the light and how much
// light reaches the surface point (distance falloff and spot cone).
LightSample sampleLight(int i, vec3 worldPos) {
    LightSample sample;
    float attenuation = 1.0;
    float cone = 1.0;

    if (uLightType[i] == 0) {
        sample.direction = normalize(-uLightDirection[i]);
    } else {
        vec3 toLight = uLightPosition[i] - worldPos;
        float dist = length(toLight);
        sample.direction = toLight / max(dist, 1e-4);
        attenuation = 1.0 / max(uLightKc[i] + uLightKl[i] * dist +
                                uLightKq[i] * dist * dist, 1e-4);

        if (uLightType[i] == 2) {
            float cosAngle = dot(-sample.direction, normalize(uLightDirection[i]));
            cone = smoothstep(uLightOuterCos[i], uLightInnerCos[i], cosAngle);
        }
    }

    sample.radiance = uLightColor[i] * uLightIntensity[i] * attenuation * cone;
    return sample;
}

// Phong: smooth diffuse + specular highlight (point and spot lights).
vec3 shadePhong(vec3 albedo, vec3 N, vec3 V, vec3 P) {
    vec3 color = albedo * uAmbient;

    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= uLightCount || uLightEnabled[i] == 0) {
            continue;
        }

        LightSample light = sampleLight(i, P);
        float ndl = max(dot(N, light.direction), 0.0);
        color += albedo * light.radiance * ndl;

        if (uLightType[i] != 0 && ndl > 0.0) {
            vec3 R = reflect(-light.direction, N);
            float spec = pow(max(dot(R, V), 0.0), max(uShininess, 1.0));
            color += uSpecularColor * light.radiance * spec;
        }
    }

    return color;
}

// Toon shading: diffuse is quantized into a few hard bands, the highlight is
// a single spotlight-like step. Gives a flat cartoon look.
float toonBand(float ndl) {
    float band = smoothstep(0.20, 0.26, ndl) * 0.35;
    band += smoothstep(0.52, 0.58, ndl) * 0.35;
    band += smoothstep(0.82, 0.88, ndl) * 0.30;
    return band;
}

vec3 shadeToon(vec3 albedo, vec3 N, vec3 V, vec3 P) {
    vec3 color = albedo * uAmbient;

    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= uLightCount || uLightEnabled[i] == 0) {
            continue;
        }

        LightSample light = sampleLight(i, P);
        float ndl = max(dot(N, light.direction), 0.0);
        color += albedo * light.radiance * toonBand(ndl);

        if (uLightType[i] != 0 && ndl > 0.0) {
            vec3 R = reflect(-light.direction, N);
            float spec = pow(max(dot(R, V), 0.0), max(uShininess, 1.0));
            color += uSpecularColor * light.radiance * 0.25 * step(0.55, spec);
        }
    }

    return color;
}

// Rim lighting: the usual diffuse term plus a Fresnel glow on grazing angles,
// which outlines the silhouette of the object.
const vec3 RIM_COLOR = vec3(0.45, 0.65, 1.0);
const float RIM_POWER = 3.0;
const float RIM_STRENGTH = 1.1;

vec3 shadeRim(vec3 albedo, vec3 N, vec3 V, vec3 P) {
    vec3 color = albedo * uAmbient;
    float lit = 0.0;

    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= uLightCount || uLightEnabled[i] == 0) {
            continue;
        }

        LightSample light = sampleLight(i, P);
        float ndl = max(dot(N, light.direction), 0.0);
        color += albedo * light.radiance * ndl;
        lit += dot(light.radiance, vec3(0.3333)) * ndl;
    }

    float fresnel = pow(1.0 - max(dot(N, V), 0.0), RIM_POWER);
    color += RIM_COLOR * fresnel * RIM_STRENGTH * (0.35 + 0.65 * clamp(lit, 0.0, 1.0));
    return color;
}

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
    vec3 color;
    if (uLightingModel == 1) {
        color = shadeToon(albedo, N, V, vWorldPos);
    } else if (uLightingModel == 2) {
        color = shadeRim(albedo, N, V, vWorldPos);
    } else {
        color = shadePhong(albedo, N, V, vWorldPos);
    }

    color += albedo * uEmissive;

    color = max(color, vec3(0.0));
    color = color / (color + vec3(1.0));  // Reinhard tone mapping
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
