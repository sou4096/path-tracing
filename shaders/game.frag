#version 430 core

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uTexture;
uniform float uTime;

void main() {
    vec3 texel = texture(uTexture, vUv).rgb;
    vec3 normal = normalize(vNormal);
    vec3 lightDirection = normalize(vec3(-0.3, 0.9, -0.4));
    float diffuse = max(dot(normal, lightDirection), 0.0);
    float laneEdge = smoothstep(0.12, 0.0, abs(abs(vWorldPosition.x) - 4.65));
    float pulse = 0.75 + 0.25 * sin(vWorldPosition.z * 1.5 - uTime * 3.0);
    vec3 emission = laneEdge * pulse * vec3(0.05, 1.1, 1.8);
    vec3 color = texel * (0.25 + diffuse * 0.8) + emission;
    fragColor = vec4(color, 1.0);
}
