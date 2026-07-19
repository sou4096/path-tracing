#version 430 core

in vec4 vColorIntensity;
out vec4 fragColor;

void main() {
    vec2 centered = gl_PointCoord * 2.0 - 1.0;
    float radiusSquared = dot(centered, centered);
    if (radiusSquared > 1.0) discard;
    float core = exp(-radiusSquared * 7.0);
    float halo = pow(max(0.0, 1.0 - radiusSquared), 2.5);
    vec3 hdr = vColorIntensity.rgb * vColorIntensity.a * (core * 1.5 + halo * 0.45);
    fragColor = vec4(hdr, clamp(halo + core, 0.0, 1.0));
}
