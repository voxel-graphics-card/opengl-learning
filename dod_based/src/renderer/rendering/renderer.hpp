#pragma once

#include <array>
#include <glad/gl.h>
#include <type_traits>

#include "../mesh/mesh.hpp"
#include "../shader/shader.hpp"
#include "gl_helper.hpp"

// DOD: renderer is a stateless system. Functions operate on mesh/shader data.
namespace renderer::frame {

template <typename... ClearBits>
void clear(ClearBits... masks) {
    static_assert((std::is_same_v<ClearBits, int> || ...),
                  "All clear mask arguments must be int-compatible GLbitfield values");
    const GLbitfield mask = (static_cast<GLbitfield>(masks) | ...);
    GLHelper::clearMask(mask);
}

void clear_color(const std::array<float, 4> &bgColor = {0.0F, 0.0F, 0.0F, 0.0F});
void draw(const mesh::Mesh &mesh, shader::Program &shader);

}  // namespace renderer::frame
