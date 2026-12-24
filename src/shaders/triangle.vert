#version 450

layout(location = 0) in vec2 position;
layout(location = 1) in vec2 instPosition;
layout(location = 2) in float instSize;
layout(location = 3) in vec4 instColor;

layout(push_constant) uniform Push
{
    float aspect;
} push;

layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec2 uv;

void main()
{
    vec2 p = position * instSize + instPosition;
    p.x = (p.x + 1.0) / push.aspect - 1.0;

    gl_Position = vec4(p, 0.0, 1.0);
    fragColor = instColor.rgb;
    uv = position;
}