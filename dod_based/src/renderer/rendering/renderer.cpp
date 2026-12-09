#include "renderer.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <string>

#include "../../core/logging/logger.hpp"

namespace renderer::frame {

namespace {

// Uploads one light's fields into the shader's `uLights[i]` struct.
void set_light(shader::Program &shaderData, int index, const light::Light &light) {
    const std::string prefix = std::format("uLights[{}]", index);
    shader::set_int(shaderData, prefix + ".type",
                    light.type == light::Type::Point ? 1 : 0);
    shader::set_vec3(shaderData, prefix + ".position", light.position);
    shader::set_vec3(shaderData, prefix + ".direction", light.direction);
    shader::set_vec3(shaderData, prefix + ".color", light.color);
    shader::set_float(shaderData, prefix + ".intensity", light.intensity);
}

}  // namespace

void clear_color(const std::array<float, 4> &bgColor) { GLHelper::clearColor(bgColor); }

void draw(const RenderItem &item, const Resources &resources,
          const glm::mat4 &viewProjection, const glm::vec3 &cameraPosition) {
    if (item.meshIndex >= resources.meshes.size() ||
        item.shaderIndex >= resources.shaders.size() ||
        item.materialIndex >= resources.materials.size()) {
        KWARN("renderer::frame::draw(RenderItem): mesh/shader/material index out of range");
        return;
    }

    const auto &material = resources.materials[item.materialIndex];
    if (material.textureIndex >= resources.textures.size()) {
        KWARN("renderer::frame::draw(RenderItem): material texture index out of range");
        return;
    }

    const auto &meshData = resources.meshes[item.meshIndex];
    auto &shaderData = resources.shaders[item.shaderIndex];

    const glm::mat3 model3{item.model};
    const glm::mat3 normalMatrix = std::abs(glm::determinant(model3)) > 1.0E-8F
                                       ? glm::transpose(glm::inverse(model3))
                                       : glm::mat3{1.0F};

    shader::use(shaderData);
    shader::set_mat4(shaderData, "uViewProj", viewProjection);
    shader::set_mat4(shaderData, "uModel", item.model);
    shader::set_mat3(shaderData, "uNormalMatrix", normalMatrix);
    shader::set_vec3(shaderData, "uCameraPosition", cameraPosition);

    shader::set_vec3(shaderData, "uAlbedoTint", material.tint);
    shader::set_vec3(shaderData, "uAmbientColor", material.ambient);
    shader::set_float(shaderData, "uShininess", material.shininess);
    shader::set_float(shaderData, "uSpecularStrength", material.specularStrength);

    // std::span has no .at(); the count is clamped so every index is in range.
    const int lightCount = static_cast<int>(
        std::min(resources.lights.size(), static_cast<std::size_t>(light::MAX_LIGHTS)));
    shader::set_int(shaderData, "uLightCount", lightCount);
    for (int i = 0; i < lightCount; ++i) {
        set_light(shaderData, i, resources.lights[static_cast<std::size_t>(i)]);
    }

    shader::set_int(shaderData, "uTexture", 0);

    texture::bind(resources.textures[material.textureIndex], 0);
    mesh::bind(meshData);

    GLHelper::drawElements(meshData.vao.id, meshData.ebo.id, meshData.primitiveMode,
                           mesh::index_count(meshData));

    mesh::unbind();
}

void draw_items(std::span<const RenderItem> items, const Resources &resources,
                const glm::mat4 &viewProjection, const glm::vec3 &cameraPosition) {
    for (const RenderItem &item : items) {
        draw(item, resources, viewProjection, cameraPosition);
    }
}

}  // namespace renderer::frame
