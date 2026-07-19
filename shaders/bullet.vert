#version 430 core

layout(location = 0) in vec4 aPositionRadius;
layout(location = 1) in vec4 aColorIntensity;

uniform mat4 uViewProjection;

out vec4 vColorIntensity;

void main() {
    vec4 clip = uViewProjection * vec4(aPositionRadius.xyz, 1.0);
    gl_Position = clip;
    gl_PointSize = clamp(aPositionRadius.w * 700.0 / max(clip.w, 0.1), 4.0, 72.0);
    vColorIntensity = aColorIntensity;
}
