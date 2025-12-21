#version 330 core
layout (location = 0) in vec3 startPos;
layout (location = 1) in vec3 endPos;
uniform mat4 model, view, projection;
uniform float t;
uniform float pi;

void main() {
    float smoothT = smoothstep(0.0, 1.0, t);
    vec3 basePos = mix(startPos, endPos, smoothT);
    
    vec3 direction = normalize(startPos); 
    float explodeFactor = sin(t * pi); // 0 -> 1 -> 0
    float amplitude = 1.1;
    
    vec3 currentPos = basePos + direction * explodeFactor * amplitude;
    
    gl_Position = projection * view * model * vec4(currentPos, 1.0);
}