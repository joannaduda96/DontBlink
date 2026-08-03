#version 330 core

layout(location = 0) in vec3 pos;
layout(location = 1) in vec2 texCoord;

uniform mat3 transform;
uniform mat3 texCoordTransform;

out vec2 atlasCoord;

void main() {
	atlasCoord = (texCoordTransform * vec3(texCoord, 1.0f)).xy;
	gl_Position = vec4(transform * vec3(pos.xy, 1.0), 1.0);
}
