#Satyam vertex

#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec4 aColor;

out vec2 UV;
out vec4 fragPosLightSpace;

uniform mat4 model = mat4(1.0);
uniform mat4 view = mat4(1.0);
uniform mat4 projection = mat4(1.0);
uniform mat4 lightSpace = mat4(1.0);

void main()
{
	UV = aUV;
	// Converting the vertex position in light space -> where it would be with respect to the light in the scene
	fragPosLightSpace = lightSpace * model * vec4(aPos, 1.0);
	vec4 pos = projection * view * model * vec4(aPos, 1.0);
	gl_Position = pos;
}

#Satyam fragment
#version 330 core

in vec2 UV;
in vec4 fragPosLightSpace;

out vec4 FragColor;

uniform vec4 color = vec4(1.0, 1.0, 1.0, 1.0); 
uniform sampler2D myTexture;
uniform vec4 tillingOffset= vec4(1.0, 1.0, 1.0, 1.0);
uniform sampler2D shadowMap;

// Returns 1.0 if the fragment is in shadow, 0.0 if lit.
float CalcShadow(vec4 posLS)
{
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
float CalcShadowPCF(vec4 posLS)
{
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
			shadow += (p.z - 0.005 > closest) ? 1.0 : 0.0;
		}
	}

	// Divided by total samples
	return shadow / 9.0;
}

void main()
{
	vec2 uv = UV * vec2(tillingOffset.x, tillingOffset.y) + vec2(tillingOffset.z, tillingOffset.w);
	// Gives 1 when object is in shadow and 0 when it is not
	// As this takes an average we get a value between 0 and 1
	float shadow = CalcShadowPCF(fragPosLightSpace); 
	FragColor = color * texture(myTexture, uv);
	// Darken the color by multiplying it with 1 - shadow
	// We do 1 - shadow because currently we are returning 1 when the pixel is in shadow so need to reverse it in order to darken the color
	FragColor *= (1.0 - shadow); 
}