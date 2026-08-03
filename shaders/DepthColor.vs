//Draw an object with a solid color
//@todo delete this make it used solid.vs
#version 330 core

layout(location = 0) in vec3 pos;

uniform mat4 M;
uniform mat4 VP;

out float frag_depth;

void main() {	
	gl_Position = VP*(M* vec4(pos, 1.0));
	frag_depth = gl_Position.z;
}
