#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <type_traits>

#include <glm/glm.hpp>

#include "../light/light.hpp"
#include "../material/material.hpp"
#include "../mesh/mesh.hpp"
#include "../shader/shader.hpp"
#include "../texture/texture.hpp"
#include "gl_helper.hpp"

// DOD: renderer is a stateless system. Functions operate on plain render data.
namespace renderer::frame {

struct RenderItem {
    std::size_t meshIndex{0};
    std::size_t shaderIndex{0};
    std::size_t materialIndex{0};
    glm::mat4 model{1.0F};
};

// Everything a draw needs, grouped so the draw signature stays short.
struct Resources {
    std::span<const mesh::Mesh> meshes{};
    std::span<shader::Program> shaders{};
    std::span<const material::Material> materials{};
    std::span<const texture::Texture> textures{};
    std::span<const light::Light> lights{};
};

template <typename... ClearBits>
void clear(ClearBits... masks) {
    static_assert((std::is_same_v<ClearBits, int> || ...),
                  "All clear mask arguments must be int-compatible GLbitfield values");
    const GLbitfield mask = (static_cast<GLbitfield>(masks) | ...);
    GLHelper::clearMask(mask);
}

void clear_color(const std::array<float, 4> &bgColor = {0.0F, 0.0F, 0.0F, 0.0F});
void draw(const RenderItem &item, const Resources &resources,
          const glm::mat4 &viewProjection, const glm::vec3 &cameraPosition);
void draw_items(std::span<const RenderItem> items, const Resources &resources,
                const glm::mat4 &viewProjection, const glm::vec3 &cameraPosition);

}  // namespace renderer::frame
