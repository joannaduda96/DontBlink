#version 330 core
layout (triangles) in;
layout (line_strip, max_vertices = 6) out;

in VS_OUT {
	vec3 pos;
    vec3 normal;
} gs_in[];

uniform mat4 VP;

const float MAGNITUDE = .5f;

void GenerateLine(int index)
{
    gl_Position = VP*vec4(gs_in[index].pos,1.0);
    EmitVertex();
    gl_Position = VP*vec4(gs_in[index].pos+gs_in[index].normal* MAGNITUDE, 1.0);
    EmitVertex();
    EndPrimitive();
}

void main()
{
    GenerateLine(0); // first vertex normal
    GenerateLine(1); // second vertex normal
    GenerateLine(2); // third vertex normal
}