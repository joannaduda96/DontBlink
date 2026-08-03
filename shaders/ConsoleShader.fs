#version 330 core

in vec2 UV;

out vec3 color;

uniform sampler2D colorTexture;
uniform sampler2D depthTexture;
uniform sampler2D normalTexture;
uniform sampler2D positionTexture;

uniform vec3 sunColor=vec3(0.05,0.05,0.07);
uniform vec3 sunDir=vec3(-.1,1,.1);
uniform vec3 lightColors[7]=vec3[7](
vec3(.02,.98,.02),
vec3(0.0,.02,.985),
vec3(.02,.98,.02),
vec3(0.0,.02,.985),
vec3(1.0,.05,.02),
vec3(1.0,.99,.985),
vec3(1.0,.99,.985));
uniform vec4 lights[7]=vec4[7](
vec4(15.0,5.0,45.0,1.0),
vec4(100.0,5.0,45.0,1.0),
vec4(15.0,5.0,0.0,1.0),
vec4(100.0,5.0,0.0,1.0),
vec4(60.0,5.0,-70.0,1.0),
vec4(100.0,55.0,-90.0,1.0),
vec4(60.0,55.0,-90.0,1.0));

void main(){
vec3 diffuse = texture( colorTexture, UV).xyz;
	float depth=texture(depthTexture,UV).x;
	vec3 normal=texture(normalTexture,UV).xyz;
	vec3 position=texture(positionTexture,UV).xyz;
	vec3 ambient=vec3(sunColor.x*diffuse.x*.05,sunColor.y*diffuse.y*.05,sunColor.z*diffuse.z*.05);
	vec3 tempColor=ambient;
	for(int j=0;j<1;j++){
		vec3 lightOffset=vec3(0.0,j*140.0,j*-80.0);
		for(int i=0;(j==0&&i<7)||(i<4);i++){
			vec3 fragToLight=vec3(lights[i].xyz+lightOffset-position);
			vec3 ld=normalize(fragToLight);
			vec3 sd=normalize(sunDir);
			vec3 fn=normalize(normal);
			float attenuation=max(5.0/(1+pow(length(fragToLight)*.4,2.0)),0.001)-.001;
			float diffuseCoefficient=max(dot(ld,fn ),0.0);
			vec3 diffuse=diffuseCoefficient*lightColors[i]*diffuse;
			tempColor=vec3(tempColor.r+attenuation*diffuse.r,tempColor.g+attenuation*diffuse.g,tempColor.b+attenuation*diffuse.b);
		}
	}

	if(UV.y>.1){
		color = .4*tempColor;
	}else{
		color = vec3(0.0,0.0,0.0);
	}
}