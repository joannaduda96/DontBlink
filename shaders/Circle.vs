//Draw a circle about the origin then transform appropriately
#version 330 core

layout(location = 0) in vec3 pos;

void main() {	
	//Position isnt actually used by the geometry shader, but we need to pass something
	gl_Position = vec4(pos, 1.0);
}
