#include "index_buffer.hpp"

#include "../rendering/gl_helper.hpp"

#include <stdexcept>

namespace renderer::index_buffer {

namespace {
constexpr GLenum TARGET = GL_ELEMENT_ARRAY_BUFFER;
}

auto create(const unsigned int *data, unsigned int count) -> Buffer {
    if (data == nullptr || count == 0) {
        throw std::invalid_argument("index_buffer::create: invalid index data");
    }

    Buffer buffer{};
    buffer.count = count;
    buffer.id = GLHelper::createAndUploadBuffer(
        TARGET, static_cast<size_t>(count) * sizeof(unsigned int), data, GL_STATIC_DRAW);
    return buffer;
}

void destroy(Buffer &buffer) noexcept {
    if (buffer.id != 0) {
        GLHelper::destroyBuffer(buffer.id);
    }
    buffer.id = 0;
    buffer.count = 0;
}

void bind(const Buffer &buffer) { GLHelper::bindBuffer(TARGET, buffer.id); }

void unbind() { GLHelper::bindBuffer(TARGET, 0); }

}  // namespace renderer::index_buffer
