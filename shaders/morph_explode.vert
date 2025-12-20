#version 330 core
layout (location = 0) in vec3 aPosStart;
layout (location = 1) in vec3 aPosEnd;
uniform mat4 model, view, projection;
uniform float t;

void main() {
    float smoothT = smoothstep(0.0, 1.0, t);
    vec3 basePos = mix(aPosStart, aPosEnd, smoothT);
    
    // 讓粒子在中途 (t=0.5) 往外炸開
    // 利用粒子原本的位置作為隨機方向
    vec3 direction = normalize(aPosStart); 
    float explodeFactor = sin(t * 3.14159); // 0 -> 1 -> 0
    
    vec3 currentPos = basePos + direction * explodeFactor * 0.5;
    
    gl_Position = projection * view * model * vec4(currentPos, 1.0);
}