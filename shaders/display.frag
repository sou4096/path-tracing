#version 430 core

in vec2 vUv;
out vec4 fragColor;

uniform sampler2D uImage;
uniform vec2 uWindowSize;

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
    vec3 mapped = hdr / (hdr + vec3(1.0));
    fragColor = vec4(pow(mapped, vec3(1.0 / 2.2)), 1.0);
}
