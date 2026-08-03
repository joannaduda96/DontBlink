//Draw an object using its untransformed vertex positions as color values
#version 330 core

layout(location = 0) in vec3 pos;

out vec3 fragColor;

uniform mat4 M;
uniform mat4 VP;

void main() {	
	gl_Position = VP * M * vec4(pos, 1.0);
	fragColor = pos.xyz + vec3(1.0, 1.0, 1.0) / 2.0;
}
