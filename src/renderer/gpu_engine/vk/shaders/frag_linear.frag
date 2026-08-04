#version 450

layout(location = 0) in vec2 vUV;

layout(set = 0, binding = 0) uniform GradientBlock {
    vec4 uStartColor;
    vec4 uEndColor;
};

layout(location = 0) out vec4 outColor;

void main() {
    outColor = mix(uStartColor, uEndColor, vUV.x);
}