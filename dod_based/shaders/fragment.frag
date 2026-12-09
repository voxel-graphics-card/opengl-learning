#version 450 core

layout (location = 0) in vec3 v3_inColor;
layout (location = 1) in vec3 v3_inNormal;
layout (location = 2) in vec2 v2_inUV;

uniform sampler2D uTexture;

layout (location = 0) out vec4 outColor;

void main()
{
    vec3 normal = normalize(v3_inNormal);
    vec3 lightDirection = normalize(vec3(0.5F, 1.0F, 0.3F));

    float ambient = 0.25F;
    float diffuse = max(dot(normal, lightDirection), 0.0F);

    vec3 texel = texture(uTexture, v2_inUV).rgb;
    outColor = vec4(texel * v3_inColor * (ambient + diffuse), 1.0F);
}
