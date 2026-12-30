#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(binding = 0) uniform UniformBufferObject // match from particle.h
{
    mat4    view;
    mat4    proj;
    vec4    centerSize;
    vec4    color;
} ubo;

out gl_PerVertex
{
    vec4 gl_Position;
};

// mesh
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;

// to frag shader
layout(location = 0) out vec2 outUV;
layout(location = 1) out vec4 outColor;

void main()
{
    vec3 camRight = vec3(ubo.view[0][0], ubo.view[1][0], ubo.view[2][0]);
    vec3 camUp = vec3(ubo.view[0][1], ubo.view[1][1], ubo.view[2][1]);

    vec3 worldPos = ubo.centerSize.xyz
                    + camRight * inPosition.x * ubo.centerSize.w
                    + camUp * inPosition.y * ubo.centerSize.w;

    gl_Position = ubo.proj * ubo.view * vec4(worldPos, 1.0);
    outUV = inUV;
    outColor = ubo.color;
}
