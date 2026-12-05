#include "vertex_buffer.hpp"

#include "../rendering/gl_helper.hpp"

namespace renderer::vertex_buffer {

namespace {
constexpr GLenum TARGET = GL_ARRAY_BUFFER;
}

auto create(const void *data, GLsizeiptr size, GLenum usage) -> Buffer {
    Buffer buffer{};
    buffer.id = GLHelper::createAndUploadBuffer(TARGET, size, data, usage);
    buffer.size = size;
    return buffer;
}

void destroy(Buffer &buffer) noexcept {
    GLHelper::destroyBuffer(buffer.id);
    buffer.id = 0;
    buffer.size = 0;
}

void bind(const Buffer &buffer) { GLHelper::bindBuffer(TARGET, buffer.id); }

void unbind() { GLHelper::bindBuffer(TARGET, 0); }

void update(Buffer &buffer, const void *data, GLsizeiptr size) {
    GLHelper::updateBufferSubData(TARGET, buffer.id, 0, size, data);
    buffer.size = size;
}

}  // namespace renderer::vertex_buffer
