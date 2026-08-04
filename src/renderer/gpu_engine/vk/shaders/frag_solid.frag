#version 450

layout(location = 0) in vec2 vUV;

layout(set = 0, binding = 0) uniform ColorBlock {
    vec4 uColor;
};

layout(location = 0) out vec4 outColor;

void main() {
    outColor = uColor;
}