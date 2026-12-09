#include "renderer.hpp"

#include <cmath>

#include "../../core/logging/logger.hpp"

namespace renderer::frame {

void clear_color(const std::array<float, 4> &bgColor) { GLHelper::clearColor(bgColor); }

void draw(const RenderItem &item, std::span<const mesh::Mesh> meshes,
          std::span<shader::Program> shaders, std::span<const texture::Texture> textures,
          const glm::mat4 &viewProjection) {
    if (item.meshIndex >= meshes.size() || item.shaderIndex >= shaders.size() ||
        item.textureIndex >= textures.size()) {
        KWARN("renderer::frame::draw(RenderItem): mesh/shader/texture index out of range");
        return;
    }

    const auto &meshData = meshes[item.meshIndex];
    auto &shaderData = shaders[item.shaderIndex];

    const glm::mat3 model3{item.model};
    const glm::mat3 normalMatrix = std::abs(glm::determinant(model3)) > 1.0E-8F
                                       ? glm::transpose(glm::inverse(model3))
                                       : glm::mat3{1.0F};

    shader::use(shaderData);
    shader::set_mat4(shaderData, "uViewProj", viewProjection);
    shader::set_mat4(shaderData, "uModel", item.model);
    shader::set_mat3(shaderData, "uNormalMatrix", normalMatrix);
    shader::set_int(shaderData, "uTexture", 0);

    texture::bind(textures[item.textureIndex], 0);
    mesh::bind(meshData);

    GLHelper::drawElements(meshData.vao.id, meshData.ebo.id, meshData.primitiveMode,
                           mesh::index_count(meshData));

    mesh::unbind();
}

void draw_items(std::span<const RenderItem> items, std::span<const mesh::Mesh> meshes,
                std::span<shader::Program> shaders, std::span<const texture::Texture> textures,
                const glm::mat4 &viewProjection) {
    for (const RenderItem &item : items) {
        draw(item, meshes, shaders, textures, viewProjection);
    }
}

}  // namespace renderer::frame
