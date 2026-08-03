//Draw an object with a solid color
#version 330 core

out vec4 fragColor;

uniform vec3 objColor;
uniform vec3 lightColor;
uniform float ambient;

void main() {
	fragColor = vec4(objColor * lightColor, 1.0) * ambient;
}
