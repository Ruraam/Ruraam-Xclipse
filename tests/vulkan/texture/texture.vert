#version 450

const vec2 positions[3] = vec2[3](vec2(-1, -1), vec2(3, -1), vec2(-1, 3));
layout(location = 0) out vec2 uv;

void main()
{
    vec2 position = positions[gl_VertexIndex];
    uv = 0.5 * position + 0.5;
    gl_Position = vec4(position, 0.0, 1.0);
}
