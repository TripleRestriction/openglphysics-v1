#version 460 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in vec2 aTex;
layout (location = 3) in vec3 aNormal;

out vec3 color;
out vec2 texCoords;
out vec3 Normal;
out vec3 crntPos;

uniform mat4 camMatrix;
uniform  mat4 model;
uniform mat4 lightSpaceMatrix;
out vec4 FragPosLightSpace;
void main()
{
crntPos = vec3(model * vec4(aPos, 1.0f));
FragPosLightSpace = lightSpaceMatrix * vec4(crntPos, 1.0);
gl_Position = camMatrix * model *vec4(aPos, 1.0f);
color = aColor;
texCoords = aTex;
Normal = mat3(transpose(inverse(model))) * aNormal;
}