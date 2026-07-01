#version 330 core

in vec3 vColor;
uniform float uOpacity;

out vec4 FragColor;

void main() {
    FragColor = vec4(vColor, uOpacity);
}
