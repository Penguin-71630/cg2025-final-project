#version 330 core
layout (location = 0) in vec3 startPos;
layout (location = 1) in vec3 endPos;
uniform mat4 model, view, projection;
uniform float t;
uniform int NUM_POINTS;

const float moveTime = 0.6;  // varies from 0.1 to 0.9

void main() {
    float ratio = float(gl_VertexID) / NUM_POINTS;

    float offset = (1.0 - moveTime) * ratio;
    float localT = clamp((t - offset) / moveTime, 0.0, 1.0);
    localT = smoothstep(0.0, 1.0, localT);
    
    vec3 finalPos = mix(startPos, endPos, localT);
    gl_Position = projection * view * model * vec4(finalPos, 1.0);
}

