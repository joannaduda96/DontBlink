#version 330 core

in vec2 UV;

out vec4 color;

uniform sampler2D Texture;
float cutoff=.1f;
uniform float X;
uniform float Y;
void main(){
	color= texture( Texture, vec2(UV.x+X,UV.y+Y));
	}