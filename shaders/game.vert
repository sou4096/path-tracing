#version 430 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUv;

uniform mat4 uViewProjection;
uniform float uTime;

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vUv;

void main() {
    vWorldPosition = aPosition;
    vNormal = aNormal;
    vUv = aUv + vec2(0.0, uTime * 0.025);
    gl_Position = uViewProjection * vec4(aPosition, 1.0);
}
