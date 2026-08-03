#version 330 core
layout (location = 0) in vec3 pos;
layout (location = 1) in vec2 texCoords;
layout (location = 2) in vec3 normal;

out VS_OUT {
	vec3 pos;
    vec3 normal;
} vs_out;

uniform mat4 M;
uniform mat4 VP;
uniform mat3 N;

void main()
{
	vs_out.pos=(M*vec4(pos,1.0)).xyz;
    vs_out.normal = normalize(N * normal);
    gl_Position = VP*(M * vec4(pos, 1.0));
}