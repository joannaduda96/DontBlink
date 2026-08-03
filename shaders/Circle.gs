//Transform a single origin point into a circle centered around it
#version 330 core

layout(points) in;
layout(line_strip, max_vertices = 128) out;

uniform mat4 M;
uniform mat4 VP;
uniform uint countVerts;

const float pi = 3.14159265359;

void main() {
	float angleInc = 2.0 * pi / float(countVerts);
	float angle = 0;
	for (uint v = uint(0); v < (countVerts + uint(1)); v++) {
		gl_Position = VP * M * vec4(cos(angle), sin(angle), 0.0, 1.0);
		EmitVertex();
		angle += angleInc;
	}
	EndPrimitive();
}
