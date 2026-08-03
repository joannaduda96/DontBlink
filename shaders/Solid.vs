//Draw an object with a solid color
#version 330 core

layout(location = 0) in vec3 pos;

uniform mat4 M;
uniform mat4 VP;

void main() {	
	gl_Position = VP*(M* vec4(pos, 1.0));
}
