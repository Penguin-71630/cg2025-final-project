#version 330 core
out vec4 FragColor;

uniform float t;

void main() {
    vec3 colorStart = vec3(0.0, 0.5, 1.0);
    vec3 colorEnd = vec3(1.0, 0.6, 0.0);
    FragColor = vec4(mix(colorStart, colorEnd, t), 1.0);
}