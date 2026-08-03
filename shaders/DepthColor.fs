//Draw an object shaded based on depth
#version 330 core

in vec3 frag_pos;
in float frag_depth;
out vec4 fragColor;

uniform vec3 color;

void main() {	
	float frag_intensity = 1.0f / (1.0f + frag_depth * 0.5);
	fragColor = vec4(color * frag_intensity, 1.0);
}
