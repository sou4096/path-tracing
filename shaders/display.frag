#version 430 core

in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uImage;
uniform vec2 uWindowSize;
uniform vec2 uTexelSize;
uniform float uBloomStrength;

void main() {
    const float sourceAspect = 640.0 / 360.0;
    float windowAspect = uWindowSize.x / max(uWindowSize.y, 1.0);
    vec2 uv = vUv;
    if (windowAspect > sourceAspect) {
        float scale = sourceAspect / windowAspect;
        uv.x = (uv.x - 0.5) / scale + 0.5;
    } else {
        float scale = windowAspect / sourceAspect;
        uv.y = (uv.y - 0.5) / scale + 0.5;
    }
    if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0)))) {
        fragColor = vec4(0.003, 0.004, 0.012, 1.0);
        return;
    }
    vec3 hdr = texture(uImage, uv).rgb;
    vec3 bloom = vec3(0.0);
    const vec2 offsets[8] = vec2[8](
        vec2(1.0, 0.0), vec2(-1.0, 0.0), vec2(0.0, 1.0), vec2(0.0, -1.0),
        vec2(2.0, 2.0), vec2(-2.0, 2.0), vec2(2.0, -2.0), vec2(-2.0, -2.0)
    );
    for (int i = 0; i < 8; ++i) {
        vec3 sampleColor = texture(uImage, uv + offsets[i] * uTexelSize * 2.0).rgb;
        bloom += max(sampleColor - vec3(0.75), vec3(0.0));
    }
    hdr += bloom * (uBloomStrength / 8.0);
    vec3 mapped = hdr / (hdr + vec3(1.0));
    fragColor = vec4(pow(mapped, vec3(1.0 / 2.2)), 1.0);
}
