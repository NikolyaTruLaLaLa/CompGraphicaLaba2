#version 330 core

in vec3 vNormal;
in vec2 vTexCoord;

out vec4 FragColor;

uniform sampler2D uTexture;
uniform vec3 uLightDir;

void main()
{
    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing)
        N = -N;
    vec3 L = normalize(uLightDir);

    float diffuse = max(dot(N, L), 0.0);
    vec3 albedo = texture(uTexture, vTexCoord).rgb;
    vec3 color = albedo * (0.35 + 0.85 * diffuse);
    FragColor = vec4(color, 1.0);
}
