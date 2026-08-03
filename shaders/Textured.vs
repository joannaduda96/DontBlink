#version 330 core

layout (location = 0) in vec3 pos;
layout (location = 1) in vec2 texCoord;
layout (location = 2) in vec3 normal;

out vec3 fragPos;
out vec2 fragTexCoord;
out vec3 fragNormal;

uniform mat4 M;
uniform mat4 VP;
uniform mat3 N;

void main() {
	fragPos=(M*vec4(pos,1.0)).xyz;	
	gl_Position = VP*(M * vec4(pos, 1.0));
	fragTexCoord = texCoord;
	//only works if M does not scale
	fragNormal=normalize(N*normal);
}
