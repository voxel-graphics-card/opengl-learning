#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <type_traits>

#include <glm/glm.hpp>

#include "../mesh/mesh.hpp"
#include "../shader/shader.hpp"
#include "../texture/texture.hpp"
#include "gl_helper.hpp"

// DOD: renderer is a stateless system. Functions operate on plain render data.
namespace renderer::frame {

struct RenderItem {
    std::size_t meshIndex{0};
    std::size_t shaderIndex{0};
    std::size_t textureIndex{0};
    glm::mat4 model{1.0F};
};

template <typename... ClearBits>
void clear(ClearBits... masks) {
    static_assert((std::is_same_v<ClearBits, int> || ...),
                  "All clear mask arguments must be int-compatible GLbitfield values");
    const GLbitfield mask = (static_cast<GLbitfield>(masks) | ...);
    GLHelper::clearMask(mask);
}

void clear_color(const std::array<float, 4> &bgColor = {0.0F, 0.0F, 0.0F, 0.0F});
void draw(const RenderItem &item, std::span<const mesh::Mesh> meshes,
          std::span<shader::Program> shaders, std::span<const texture::Texture> textures,
          const glm::mat4 &viewProjection);
void draw_items(std::span<const RenderItem> items, std::span<const mesh::Mesh> meshes,
                std::span<shader::Program> shaders, std::span<const texture::Texture> textures,
                const glm::mat4 &viewProjection);

}  // namespace renderer::frame
