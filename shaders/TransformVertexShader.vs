#version 330 core

// Input vertex data, different for all executions of this shader.
layout(location = 0) in vec3 vertexPosition_modelspace;
layout(location = 1) in vec3 vertexColor;
layout(location = 2) in vec3 vertexNormal;


// Output data ; will be interpolated for each fragment.
out vec3 fragmentColor;
out vec3 fragmentNormal;
out vec3 fragPos;
out vec3 eyePos;

// Values that stay constant for the whole mesh.
uniform mat4 VP;
uniform mat4 M;
uniform vec3 eye;

void main(){	

	// Output position of the vertex, in clip space : MVP * position
	gl_Position =  VP * (M * vec4(vertexPosition_modelspace,1.0));

fragPos=(M * vec4(vertexPosition_modelspace,1.0)).xyz;
	fragmentColor = vertexColor;
	fragmentNormal=normalize(vec3(M*vec4(normalize(vertexNormal),0.0)));
	eyePos=eye;
}