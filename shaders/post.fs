#version 330 core

in vec2 UV;

out vec3 color;

uniform sampler2D colorTexture;
uniform sampler2D depthTexture;
uniform sampler2D normalTexture;
uniform sampler2D positionTexture;

uniform vec3 sunColor=vec3(0.05,0.05,0.06);
uniform vec3 sunDir=vec3(-.1,1,-.1);
uniform vec3 lightColors[7]=vec3[7](
vec3(.02,.98,.02),
vec3(0.02,.02,.8),
vec3(.02,.98,.02),
vec3(0.02,.02,.8),
vec3(1.0,.05,.02),
vec3(1.0,.8,.7),
vec3(1.0,.8,.7));
uniform vec4 lights[7]=vec4[7](
vec4(9.0,5.0,0.0,.3),
vec4(-9.0,5.0,0.0,.3),
vec4(9.0,5.0,9.0,.3),
vec4(-9.0,5.0,9.0,.3),
vec4(0.0,5.0,-30.0,1.0),
vec4(15.0,15.0,-33.0,2.0),
vec4(5.0,15.0,-33.0,2.0));


void main(){
	vec3 diffuse = texture( colorTexture, UV).xyz;
	float depth=texture(depthTexture,UV).x;
	vec3 normal=texture(normalTexture,UV).xyz;
	vec3 position=texture(positionTexture,UV).xyz;
	vec3 fn=normalize(normal);
	vec3 sd=dot(normalize(sunDir),fn)*sunColor;
	vec3 ambient=vec3(.1*diffuse.x*sunColor.x,
	.1*diffuse.y*sunColor.y,
	.1*diffuse.z*sunColor.z);
	vec3 tempColor=ambient;
	for(int j=0;j<1;j++){
		vec3 lightOffset=vec3(0.0,j*140.0,j*-80.0);
		for(int i=0;(j==0&&i<7)||(i<4);i++){
			vec3 fragToLight=vec3(lights[i].xyz+lightOffset-position);
			vec3 ld=normalize(fragToLight);
			
			float attenuation=max(lights[i].w/(1+pow(length(fragToLight)*.15,2.0)),0.1)-.1;
			float diffuseCoefficient=max(dot(ld,fn ),0.0);
			vec3 fragDiffuse=diffuseCoefficient*lightColors[i]*diffuse;
			tempColor=vec3(tempColor.r+attenuation*fragDiffuse.r,tempColor.g+attenuation*fragDiffuse.g,tempColor.b+attenuation*fragDiffuse.b);
		}
	}
	color=tempColor;
}
