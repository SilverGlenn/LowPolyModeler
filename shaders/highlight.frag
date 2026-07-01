#version 330 core

uniform vec3 uHighlightColor;
uniform float uOpacity;

out vec4 FragColor;

void main() {
    FragColor = vec4(uHighlightColor, uOpacity);
}
