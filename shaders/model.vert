#version 450
#extension GL_ARB_separate_shader_objects : enable

struct SpotLight
{
    vec4 position;
    vec4 direction;
    vec4 color;
    vec4 params;
};

layout(binding = 0) uniform UniformBufferObject // ModelUBO from model.h NEEDS to match the here
{
    mat4 model;
    mat4 view;
    mat4 proj;
    vec4 color;
    vec4 ambient;
    vec4 lightInfo;
    SpotLight lights[5];
} ubo;

out gl_PerVertex
{
    vec4 gl_Position;
};

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;

layout(location = 0) out vec2 outUV;
layout(location = 1) out vec4 outNormal;
layout(location = 2) out vec4 outColorMod;
layout(location = 3) out vec3 outWorldPos;

void main()
{
    vec4 worldPos = ubo.model * vec4(inPosition, 1.0); // object space to world space

    outUV = inUV;
    outNormal = vec4(mat3(ubo.model) * inNormal, 0.0); // rotate the normal with object
    outColorMod = ubo.color;
    outWorldPos = worldPos.xyz;

    gl_Position = ubo.proj * ubo.view * worldPos;
}
