#version 330 core
layout (location = 0) in vec3 aPosStart;
layout (location = 1) in vec3 aPosEnd;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform float t;

void main() {
    vec3 currentPos = mix(aPosStart, aPosEnd, t);
    gl_Position = projection * view * model * vec4(currentPos, 1.0);
}