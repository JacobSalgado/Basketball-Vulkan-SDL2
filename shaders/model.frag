#version 450
#extension GL_ARB_separate_shader_objects : enable

struct SpotLight
{
    vec4 position;
    vec4 direction;
    vec4 color;
    vec4 params;
};

layout(binding = 0) uniform UniformBufferObject
{
    mat4 model;
    mat4 view;
    mat4 proj;
    vec4 color;
    vec4 ambient;
    vec4 lightInfo;
    SpotLight lights[5];
} ubo;

layout(binding = 1) uniform sampler2D texSampler;

layout(location = 0) in vec2 inUV;
layout(location = 1) in vec4 inNormal;
layout(location = 2) in vec4 inColorMod;
layout(location = 3) in vec3 inWorldPos;

layout(location = 0) out vec4 outColor;

vec3 spot_contribution(SpotLight s, vec3 N, vec3 P)
{
    vec3 toLight = s.position.xyz - P;
    float dist = length(toLight);
    vec3 L = toLight / dist; // pixels to the light

    float diffuse = max(dot(N, L), 0.0); // facing the light

    float theta = dot(-L, normalize(s.direction.xyz)); // is it inside the cone?
    float cosInner = s.direction.w;
    float cosOuter = s.params.x;
    float cone = clamp((theta - cosOuter) / max(cosInner - cosOuter, 0.0001), 0.0, 1.0);

    float atten = 1.0 / (1.0 + pow(dist / s.position.w, 2.0)); // distance falloff

    return s.color.rgb * s.color.a * diffuse * cone * atten;
}

void main()
{
    vec4 texColor = texture(texSampler, inUV);
    vec3 N = normalize(inNormal.xyz);
    vec3 light = ubo.ambient.rgb;

    int count = min(int(ubo.lightInfo.x), 5);
    for (int i = 0; i < count; i++)
        light += spot_contribution(ubo.lights[i], N, inWorldPos);

    outColor = vec4(texColor.rgb * inColorMod.rgb * light, texColor.a * inColorMod.a);
}
