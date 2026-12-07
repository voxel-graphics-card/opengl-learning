#pragma once

#include <array>
#include <span>
#include <type_traits>

#include <glm/glm.hpp>

#include "../mesh/mesh.hpp"
#include "../shader/shader.hpp"
#include "gl_helper.hpp"

// DOD: renderer is a stateless system. Functions operate on plain render data.
namespace renderer::frame {

struct RenderItem {
    const mesh::Mesh *mesh{nullptr};
    shader::Program *shader{nullptr};  // non-const: uniform cache may be updated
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
void draw(const mesh::Mesh &mesh, shader::Program &shader);
void draw(const RenderItem &item);
void draw_items(std::span<const RenderItem> items);

}  // namespace renderer::frame
