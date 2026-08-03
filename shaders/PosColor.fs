//Draw an object using its untransformed vertex positions as color values
#version 330 core

in vec3 fragColor;

out vec4 color;

void main() {
	color = vec4(fragColor, 1.0);
}
