#version 330 core
layout (location = 0) in vec3 aPosStart;
layout (location = 1) in vec3 aPosEnd;
uniform mat4 model, view, projection;
uniform float t;

void main() {
    // Smoothstep 讓 t 在頭尾變慢
    float smoothT = smoothstep(0.0, 1.0, t);
    vec3 currentPos = mix(aPosStart, aPosEnd, smoothT);
    gl_Position = projection * view * model * vec4(currentPos, 1.0);
}