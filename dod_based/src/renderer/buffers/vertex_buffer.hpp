#pragma once

#include <glad/gl.h>

#include <cstddef>

// DOD: plain GPU buffer handle/data.
namespace renderer::vertex_buffer {

struct Buffer {
    GLuint id{0};
    GLsizeiptr size{0};
};

[[nodiscard]] auto create(const void *data, GLsizeiptr size, GLenum usage = GL_STATIC_DRAW)
    -> Buffer;
void destroy(Buffer &buffer) noexcept;
void bind(const Buffer &buffer);
void unbind();
void update(Buffer &buffer, const void *data, GLsizeiptr size);

}  // namespace renderer::vertex_buffer
