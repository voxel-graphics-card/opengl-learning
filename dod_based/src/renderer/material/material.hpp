#pragma once

#include <cstddef>

#include <glm/glm.hpp>

// DOD: a material is plain data. The renderer uploads it as uniforms; the shader
// owns the lighting math. Textures are referenced by index like meshes/shaders.
namespace renderer::material {

struct Material {
    std::size_t textureIndex{0};
    glm::vec3 tint{1.0F};               // multiplied with the sampled texture
    glm::vec3 ambient{0.12F};           // ambient light color
    float shininess{24.0F};             // Blinn-Phong exponent
    float specularStrength{0.5F};       // scales the highlight
};

}  // namespace renderer::material
