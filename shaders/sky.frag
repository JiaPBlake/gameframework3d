#version 450
#extension GL_ARB_separate_shader_objects : enable

layout(binding = 1) uniform sampler2D texSampler;

layout(location = 0) in vec2 fragTexCoord;
layout(location = 1) in vec4 colorMod;

layout(location = 0) out vec4 outColor;


void main()
{
    vec4 baseColor = texture(texSampler, fragTexCoord);

    //can use the colorMod to do things like fade a Day sky into Night
    outColor = baseColor; //* colorMod

}