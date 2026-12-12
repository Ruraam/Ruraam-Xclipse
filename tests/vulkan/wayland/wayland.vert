#version 450

const vec2 positions[3] = vec2[3](vec2(-0.75, -0.75), vec2(0.75, -0.75), vec2(0.0, 0.75));
const vec2 texcoords[3] = vec2[3](vec2(0, 0), vec2(1, 0), vec2(0.5, 1));
layout(location = 0) out vec2 uv;

void main()
{
    gl_Position = vec4(positions[gl_VertexIndex], 0, 1);
    uv = texcoords[gl_VertexIndex];
}
