// Receve a color as uniform and color the entire thing like that
// I hate getting things as uniform because it means so many calls between cpu and gpu that are far apart. I wish they were close friends
#Satyam vertex

#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec4 aColor;

out vec4 fragPosLightSpace;
out vec3 worldPos;
out vec3 worldNormal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightSpace = mat4(1.0);

void main()
{
	// Converting the vertex position in light space -> where it would be with respect to the light in the scene
	fragPosLightSpace = lightSpace * model * vec4(aPos, 1.0);
	worldNormal = mat3(transpose(inverse(model))) * aNormal;
	worldPos = (model * vec4(aPos, 1.0)).xyz;
	vec4 pos = projection * view * model * vec4(aPos,1.0);
	gl_Position = pos;
}

#Satyam fragment
#version 330 core

in vec4 fragPosLightSpace;
in vec3 worldPos;
in vec3 worldNormal;

out vec4 FragColor;

uniform vec4 color;
uniform sampler2D shadowMap;

uniform vec3 lightDir;
uniform vec3 spotPos;
uniform vec3 spotDir;
uniform float cosInner;
uniform float cosOuter;
uniform float spotRange; 
uniform int lightType;

// Get the direction to each fragment from the spotlight
// As these are normalized we get a value between -1 and 1 referring to cos(theta) as A.B = ||A|| ||B|| cos(theta) -> here ||A|| = ||B|| = 1 so A.B = cos(theta)
// Now we use smoothstep to determine if the an area gets light or not depending on the fov, also smoothstep smooths the transition from full light to no light.
float SpotFactor()
{
	vec3 toFrag = normalize(worldPos - spotPos);
	float cosTheta = dot(toFrag, spotDir);          
	return smoothstep(cosOuter, cosInner, cosTheta); // 0 outside, 1 in the core, soft in between
}

// After we get the length of how far is our spotlight from the pixel position in worlspace
// We divide it by max distance we want the spotlight to have. This makes the range go from 0-1
// We subtract from 1 as we want to reverse the range - when distance is smallest then highest strength that is one and when it is more or equal to the range then 0 or negative value (clamped)
float Attenuation()
{
	float dist = length(worldPos - spotPos);
	float a = clamp(1.0 - (dist / spotRange), 0.0, 1.0);
	return a * a;          // squared so it eases out instead of fading linearly
}

// Returns 1.0 if the fragment is in shadow, 0.0 if lit.
float CalcShadow(vec4 posLS)
{
	if (posLS.w <= 0.0) return 0.0;

	// Converting Homogenous coordinates to cartesian coordinates -> Perspective divide
	// When we are using orthographic projection matrix for directional light, w is 1 but this is a general case for other lights as well
	vec3 p = posLS.xyz / posLS.w;   
	// Converts the CVV from -1 - 1 to 0 - 1
	p = p * 0.5 + 0.5;              

	// Beyond far clip of the light so treat it as lit
	if (p.z > 1.0) return 0.0;      

	// As the shadow map was created in clip space we can sample that texture the same way.
	// It holds the depth of the closest surface the light can see
	// Here we sample it and get the depth value in that pixel
	float closest = texture(shadowMap, p.xy).r;
	// Then we compare if the z value of p is more than the the value we got from the texture
	// If it is that means p is in the shadow or being overlapped by anything, and if it less than the closest that means there is nothing in front of it and should be rendered normally
	// The 0.005 bias stops a surface from shadowing itself (shadow acne) caused by depth precision
	// and texel-center sampling. Too large a bias detaches shadows from their casters (peter-panning).
	return (p.z - 0.005 > closest) ? 1.0 : 0.0;
}

// Percentage Closer Filtering: soft shadow edges, 9 shadow map samples per fragment
float CalcShadowPCF(vec4 posLS, float bias)
{
	if (posLS.w <= 0.0) return 0.0;               

	vec3 p = posLS.xyz / posLS.w; // Same as above
	p = p * 0.5 + 0.5;

	// Outside the CVV so don't compute
	if (p.z > 1.0) return 0.0; 

	// Takes the lowest mipmap so that we can do 1/totalX and 1/totalY pixels to get the size of one texel in UV space
	vec2 texelSize = 1.0 / vec2(textureSize(shadowMap, 0));
	float shadow = 0.0;

	// sampling the texture from one unit * texelSize right left up down center diagonally
	// Adding the value of the shadow in all those areas to take up an average at the end
	// This just blurs the final output rather than having a hard output
	for (int x = -1; x <= 1; x++)
	{
		for (int y = -1; y <= 1; y++)
		{
			float closest = texture(shadowMap, p.xy + vec2(x, y) * texelSize).r;
			// Same thing as above
			shadow += (p.z - bias > closest) ? 1.0 : 0.0;
		}
	}

	// Divided by total samples
	return shadow / 9.0;
}

void main()
{
	vec3 N = normalize(worldNormal);
	vec3 L;
	if(lightType == 0) // Directional
		 L = normalize(-lightDir);
	else // Spotlight
		L = normalize(spotPos - worldPos);

	// Diffuse light for showing light impact
	float diffuse = max(dot(N, L), 0.0); 

	// Change of bias as per the angle of the light. Less bias when head on as depth barely changes. More bias on grazing angles as depth changes a lot across one texel
	// as N and L are normalized dot gives us the angle between them
	// Surface orientation	      dot(N, L)	  1 - dot	bias
	// Facing the light head-on	  1.0	      0.0	    0.0005 (the floor)
	// 60° tilted	              0.5	      0.5	    0.0025
	// Nearly edge-on			 ~0.0		  ~1.0		0.005
	float bias = max(0.005 * (1.0 - dot(N, L)), 0.0005); 
	float shadow = CalcShadowPCF(fragPosLightSpace, bias);

	float light = 0;
	if(lightType == 0) light = diffuse * (1.0 - shadow); 
	// Spot Factor gives is the circle/cone type affect
	// Attenuation just controls the strength
	else light = SpotFactor() * Attenuation() * diffuse * (1.0 - shadow); 
 	FragColor = vec4(color.rgb * (0.1 + light), color.a);
}
