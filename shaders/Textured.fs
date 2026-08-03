#version 330 core
const uint MAX_LIGHTS = uint(3);
out vec4 fragColor;

in vec3 fragPos;
in vec2 fragTexCoord;
in vec3 fragNormal;

uniform sampler2D sampler;

struct light{
	vec3 pos;
	vec4 intensity;//(r,g,b,i)
	uint visible;//1=true, else=false
};
uniform light lights[MAX_LIGHTS];

struct dLight{
	vec3 dir;
	vec4 intensity;
};

dLight sun=dLight(normalize(vec3(-1,-2,-1)),vec4(1));

vec3 CalcDirLight(dLight l,vec3 n){
	//diffuse
	vec3 lightDir = normalize(-l.dir);
	float diff=max(dot(n,lightDir),0.0);
	vec3 diffuse= l.intensity.w*l.intensity.xyz* 			diff*(texture(sampler, fragTexCoord).rgb);

	return diffuse;
}

vec3 CalcPointLight(light l,vec3 n,vec3 pos){
	//diffuse
	vec3 fragToLight=l.pos-pos;
	float diff=max(dot(n,normalize(fragToLight)),0);
	float denom=length(fragToLight)*length(fragToLight);
	vec3 diffuse= (l.intensity.w*l.intensity.xyz* 			diff*(texture(sampler, fragTexCoord).rgb))/denom;

	return diffuse;
}

void main() {
	vec3 matDiffuseColor=texture(sampler, fragTexCoord).rgb;
	vec3 ambient=.1f*matDiffuseColor;
	vec3 N=normalize(fragNormal);

	//directional lights
	vec3 result=CalcDirLight(sun,N);

	//point lights
	for(uint i = uint(0); i < MAX_LIGHTS; i++){
		if(lights[i].visible==uint(1)){
			result+=CalcPointLight(lights[i],N,fragPos);
		}
	}
	result+=ambient;
	fragColor=vec4(result,1);
}
