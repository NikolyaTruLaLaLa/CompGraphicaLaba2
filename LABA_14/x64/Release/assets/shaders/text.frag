#version 330 core

in vec2 vUv;

uniform sampler2D uAtlas;
uniform vec4 uColor;

out vec4 FragColor;

void main() {
    float alpha = texture(uAtlas, vUv).a;
    FragColor = vec4(uColor.rgb, uColor.a * alpha);
}
