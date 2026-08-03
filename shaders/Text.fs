#version 330 core

in vec2 atlasCoord;

uniform sampler2D fontAtlas;
uniform vec3 fontColor;

out vec4 color;

void main() {
	color.xyz = fontColor;
	color.w = texture(fontAtlas, atlasCoord).x;
}
