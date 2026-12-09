#version 450 core

// Keep MAX_LIGHTS in sync with renderer::light::MAX_LIGHTS in light.hpp.
const int MAX_LIGHTS = 4;

struct Light {
    int type;        // 0 = directional, 1 = point
    vec3 position;   // point lights only
    vec3 direction;  // direction the rays travel
    vec3 color;
    float intensity;
};

layout (location = 0) in vec3 v3_inColor;
layout (location = 1) in vec3 v3_inNormal;
layout (location = 2) in vec2 v2_inUV;
layout (location = 3) in vec3 v3_inWorldPosition;

uniform sampler2D uTexture;
uniform vec3 uCameraPosition;

// Material, uploaded by renderer::frame::draw.
uniform vec3 uAlbedoTint;
uniform vec3 uAmbientColor;
uniform float uShininess;
uniform float uSpecularStrength;

// Lights, uploaded as a fixed-size array.
uniform int uLightCount;
uniform Light uLights[MAX_LIGHTS];

layout (location = 0) out vec4 outColor;

void main()
{
    vec3 normal = normalize(v3_inNormal);
    vec3 viewDir = normalize(uCameraPosition - v3_inWorldPosition);
    vec3 albedo = texture(uTexture, v2_inUV).rgb * v3_inColor * uAlbedoTint;

    vec3 result = albedo * uAmbientColor;

    for (int i = 0; i < uLightCount; ++i) {
        Light light = uLights[i];

        vec3 toLight;
        float attenuation = 1.0;
        if (light.type == 1) {
            vec3 offset = light.position - v3_inWorldPosition;
            float dist = length(offset);
            toLight = offset / max(dist, 1.0e-4);
            attenuation = 1.0 / (1.0 + 0.09 * dist + 0.032 * dist * dist);
        } else {
            toLight = normalize(-light.direction);
        }

        vec3 radiance = light.color * light.intensity * attenuation;

        // Diffuse is tinted by the albedo; specular is not (dielectric).
        float diffuse = max(dot(normal, toLight), 0.0);
        result += albedo * diffuse * radiance;

        vec3 halfSum = toLight + viewDir;
        if (dot(halfSum, halfSum) > 0.0) {
            vec3 halfway = normalize(halfSum);
            float spec = pow(max(dot(normal, halfway), 0.0), uShininess);
            result += spec * uSpecularStrength * radiance;
        }
    }

    outColor = vec4(result, 1.0F);
}
