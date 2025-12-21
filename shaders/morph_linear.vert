#version 330 core
layout (location = 0) in vec3 startPos;
layout (location = 1) in vec3 endPos;
uniform mat4 model, view, projection;
uniform float t;

void main() {
    vec3 currentPos = mix(startPos, endPos, t);
    gl_Position = projection * view * model * vec4(currentPos, 1.0);
}