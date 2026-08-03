#version 330 core
//#define MAX_LIGHTS 10;
vec3 light1=vec3(10.0f,10.0f,10.0f);
vec3 light1C=vec3(1.0f,.9f,.9f);

// Interpolated values from the vertex shaders
in vec3 fragmentColor;
in vec3 fragmentNormal;
in vec3 fragPos;
in vec3 eyePos;

// Ouput data
out vec3 color;

void main(){

//ambient
float ambientStrength=.1f;
vec3 ambient=ambientStrength*light1C;

//diffuse
vec3 lightDir=normalize(light1-fragPos);
vec3 norm=normalize(fragmentNormal);
float diff=max(dot(lightDir,norm),0);
vec3 diffuse=diff*light1C;

//specular
float specularStrength = 0.5;
vec3 viewDir=normalize(eyePos-fragPos);
vec3 reflectDir = reflect(-lightDir, norm);
float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
vec3 specular = specularStrength * spec * light1C;
	vec3 normal=vec3(fragmentNormal.x,fragmentNormal.y,fragmentNormal.z);
	vec3 position=fragPos;
color=fragmentColor*(ambient+diffuse+specular);
}