#version 450 core

layout (location = 0) in vec3 v3_inPosition;
layout (location = 1) in vec3 v3_inColor;
layout (location = 2) in vec3 v3_inNormal;
layout (location = 3) in vec2 v2_inUV;

uniform mat4 uModel;
uniform mat4 uViewProj;
uniform mat3 uNormalMatrix;

layout (location = 0) out vec3 v3_outColor;
layout (location = 1) out vec3 v3_outNormal;
layout (location = 2) out vec2 v2_outUV;
layout (location = 3) out vec3 v3_outWorldPosition;

void main()
{
    vec4 worldPosition = uModel * vec4(v3_inPosition, 1.0F);
    gl_Position = uViewProj * worldPosition;

    v3_outColor = v3_inColor;
    v3_outNormal = uNormalMatrix * v3_inNormal;
    v2_outUV = v2_inUV;
    v3_outWorldPosition = worldPosition.xyz;
}
