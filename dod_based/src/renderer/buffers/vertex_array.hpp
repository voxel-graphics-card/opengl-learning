#pragma once

#include <glad/gl.h>

#include "buffer_layout.hpp"
#include "vertex_buffer.hpp"

// DOD: plain VAO state.
namespace renderer::vertex_array {

struct Array {
    GLuint id{0};
    GLuint attributeIndex{0};
    GLuint bindingIndex{0};
};

[[nodiscard]] auto create() -> Array;
void destroy(Array &vao) noexcept;
void bind(const Array &vao);
void unbind();
void add_vertex_buffer(Array &vao, const renderer::vertex_buffer::Buffer &vbo,
                       const BufferLayout &layout);

}  // namespace renderer::vertex_array
