#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(binding = 0) uniform UniformBufferObject // match from particle.h
{
    mat4    view;
    mat4    proj;
    vec4    centerSize;
    vec4    color;
} ubo;

// must matches out vertex shader
layout(location = 0) in vec2 inUV;
layout(location = 1) in vec4 inColor;

layout(location = 0) out vec4 outColor;

void main()
{
    float d = length(inUV - vec2(0.5)) * 2.0;
    float glow = 1.0 - smoothstep(0.0, 1.0, d);
    glow *= glow;
    //outColor = vec4(inColor.rgb * inColor.a * glow, 1.0);
    outColor = vec4(1.0);
}
