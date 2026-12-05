#pragma once

#include <glad/gl.h>

// DOD: plain index buffer handle/data.
namespace renderer::index_buffer {

struct Buffer {
    GLuint id{0};
    GLuint count{0};
};

[[nodiscard]] auto create(const unsigned int *data, unsigned int count) -> Buffer;
void destroy(Buffer &buffer) noexcept;
void bind(const Buffer &buffer);
void unbind();

}  // namespace renderer::index_buffer
