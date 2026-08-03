//Draw an object with lighting
#version 330 core

in vec3 fragPos;
in vec3 fragmentColor;
in vec2 fragTexCoord;
in vec3 fragNormal;
in mat3 TBN;

out vec4 color;
struct DirectionalLight{
	vec3 color;
	vec3 dir;
	float intensity;
};
struct Light{
	vec3 color;
	vec3 pos;
	float intensity;
};

const int numLights=2;
const int numDirectionalLights=1;

uniform DirectionalLight dl[numDirectionalLights];
uniform Light l[numLights];

uniform vec3 cameraPos;
uniform vec3 cameraDir;

uniform sampler2D albedoSampler;
uniform sampler2D normalSampler;
uniform sampler2D roughnessSampler;
uniform sampler2D aoSampler;

uniform float metallic=0.0f;
uniform float specularPower=10.0f;
uniform float screenGamma=2.2f;
uniform float camToFocalPoint=1.0f;

const float PI = 3.14159265359;

float DistributionGGX(vec3 N, vec3 H, float roughness){
	float NdotH = max(dot(N, H), 0.0);
	NdotH = NdotH*NdotH;
	float nom   = pow(roughness,4);
	float denom = NdotH * (nom - 1.0) + 1.0;
	denom=PI*denom*denom;
    return nom / denom;
}

float GeometrySchlickGGX(float NdotV, float roughness){
	float r = roughness + 1.0f;
    float k = (r * r) / 8.0;
    float denom = NdotV * (1.0 - k) + k;
    return NdotV / denom;
}

float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness){
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);
    return ggx1 * ggx2;
}

vec3 fresnelSchlick(float cosTheta, vec3 F0){
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

void main() {
	vec3 normal = texture(normalSampler,fragTexCoord).rgb;
	normal = normalize(normal*2.0-1.0);
	normal = -normalize(TBN*normal);
	vec3 camPos=cameraPos-(camToFocalPoint*normalize(cameraDir));
	vec3 cameraToPos = camPos-fragPos;

	vec3 N = normalize(normal);//normal vector
	vec3 V = normalize(cameraToPos);//view vector

	vec3 albedoMap=vec3(texture(albedoSampler, fragTexCoord));
	float roughnessMap=clamp(texture(roughnessSampler, fragTexCoord).x,0.01f,1.0f);
	float aoMap=texture(aoSampler, fragTexCoord).x;
	
	// calculate reflectance at normal incidence; if dia-electric (like plastic) use F0 
	// of 0.04 and if it's a metal, use the albedo color as F0 (metallic workflow)    
	vec3 F0 = vec3(0.04); 
	F0 = mix(F0, albedoMap, metallic);

	// reflectance equation
	vec3 Lo=vec3(0.0f);

	//directional lighting
	for(int i=0;i<numDirectionalLights;i++){
		vec3 L = normalize(dl[i].dir);//light vector
		vec3 H = normalize(V+L);//halfway vector

		float attenuation=dl[i].intensity;
		vec3 radiance = dl[i].color*attenuation;
		
		//cook torrence
		float NDF = DistributionGGX(N, H, roughnessMap);   
        	float G   = GeometrySmith(N, V, L, roughnessMap);      
        	vec3 F    = fresnelSchlick(max(dot(H, V), 0.0), F0);

		vec3 nominator    = NDF * G * F; 
		float denominator = 4 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.001; // 0.001 to prevent divide by zero.
		vec3 specular = nominator / denominator;

		// kS is equal to Fresnel
		vec3 kS = F;
		// for energy conservation, the diffuse and specular light can't
		// be above 1.0 (unless the surface emits light); to preserve this
   		// relationship the diffuse component (kD) should equal 1.0 - kS.
		vec3 kD = vec3(1.0) - kS;
		// multiply kD by the inverse metalness such that only non-metals 
		// have diffuse lighting, or a linear blend if partly metal (pure metals
		// have no diffuse light).
		kD *= 1.0 - metallic;	  

		// scale light by NdotL
		float NdotL = max(dot(N, L), 0.0);  
      
		// add to outgoing radiance Lo
		Lo += (kD * albedoMap / PI + specular) * radiance * NdotL;  // note that we already multiplied the BRDF by the Fresnel (kS) so we won't multiply by kS again
	}

	//point lighting
	for(int i=0;i<numLights;i++){
		vec3 lightToPos = l[i].pos-fragPos;
		vec3 L = normalize(lightToPos);//light vector
		vec3 H = normalize(V+L);//halfway vector

		float distance=length(lightToPos);
		float attenuation=l[i].intensity/(distance*distance);
		vec3 radiance = l[i].color*attenuation;
		
		//cook torrence
		float NDF = DistributionGGX(N, H, roughnessMap);   
        	float G   = GeometrySmith(N, V, L, roughnessMap);      
        	vec3 F    = fresnelSchlick(max(dot(H, V), 0.0), F0);

		vec3 nominator    = NDF * G * F; 
		float denominator = 4 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.001; // 0.001 to prevent divide by zero.
		vec3 specular = nominator / denominator;

		// kS is equal to Fresnel
		vec3 kS = F;
		// for energy conservation, the diffuse and specular light can't
		// be above 1.0 (unless the surface emits light); to preserve this
   		// relationship the diffuse component (kD) should equal 1.0 - kS.
		vec3 kD = vec3(1.0) - kS;
		// multiply kD by the inverse metalness such that only non-metals 
		// have diffuse lighting, or a linear blend if partly metal (pure metals
		// have no diffuse light).
		kD *= 1.0 - metallic;	  

		// scale light by NdotL
		float NdotL = max(dot(N, L), 0.0);  
      
		// add to outgoing radiance Lo
		Lo += (kD * albedoMap / PI + specular) * radiance * NdotL;  // note that we already multiplied the BRDF by the Fresnel (kS) so we won't multiply by kS again
	}


	// ambient
	vec3 ambient = vec3(0.03) * albedoMap * aoMap;
	vec3 col = ambient + Lo;

	// HDR tonemapping
	//col = col / (col + vec3(1.0));
	// gamma correct
	col = pow(col, vec3(1.0/screenGamma)); 
	color = vec4(col, 1.0);
}
