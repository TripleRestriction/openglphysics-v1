#version 460 core
out vec4 FragColor;
in vec3 color;
in vec2 texCoords;
uniform sampler2D tex0;
in vec3 Normal;
in vec3 crntPos;
uniform vec3 camPos;
uniform vec3 lightPos;
uniform sampler2D shadowMap;
in vec4 FragPosLightSpace;

float shadowAmount()
{
vec3 p = FragPosLightSpace.xyz / FragPosLightSpace.w;
p = p * 0.5 + 0.5;
if (p.z > 1.0) return 0.0;
float bias = 0.005;
float shadow = 0.0;
vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
for(int x = -1; x <= 1; ++x)
{
    for(int y = -1; y <= 1; ++y)
    {
        float pcfDepth = texture(shadowMap, p.xy + vec2(x, y) * texelSize).r; 
        shadow += p.z - bias > pcfDepth ? 1.0 : 0.0;        
    }    
}
shadow /= 9.0;
return shadow;
}

void main()
{
vec3 normal = normalize(Normal);
vec3 lightDirection = normalize(lightPos - crntPos);
float diffuse = max(dot(normal, lightDirection), 0.0f);
float specularLight = 0.50f;
vec3 viewDirection = normalize(camPos - crntPos);
vec3 reflectionDirection = reflect(-lightDirection, normal);
float specAmount = pow(max(dot(viewDirection, reflectionDirection), 0.0f), 8);
float specular = specAmount * specularLight;
float lit = 1.0 - shadowAmount();
FragColor = texture(tex0, texCoords) * (0.3f + lit * (diffuse + specular));
//FragColor = vec4(color, 1.0);
}