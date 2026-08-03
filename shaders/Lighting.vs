//Draw an object with lighting
#version 330 core

layout(location = 0) in vec3 pos;
layout(location = 1) in vec2 texCoord;
layout(location = 2) in vec3 normal;
layout(location = 3) in vec3 tangent;
layout(location = 4) in vec3 bitangent;

out vec3 fragPos;
out vec3 fragmentColor;
out vec2 fragTexCoord;
out vec3 fragNormal;
out mat3 TBN;

uniform mat4 M;
uniform mat4 VP;

void main() {	
	fragPos=(M*vec4(pos,1.0f)).xyz;
	fragTexCoord=texCoord;
	fragNormal=mat3(M)*normal;
	gl_Position = VP * M * vec4(pos, 1.0);
	fragmentColor = vec3(.6,.8,.4);
	vec3 T = normalize(vec3(M * vec4(tangent,   0.0)));
   	vec3 B = normalize(vec3(M * vec4(bitangent, 0.0)));
   	vec3 N = normalize(vec3(M * vec4(normal,    0.0)));
   	TBN = mat3(T, B, N);
}
