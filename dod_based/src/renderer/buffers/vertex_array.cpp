#include "vertex_array.hpp"

#include "../rendering/gl_helper.hpp"

namespace renderer::vertex_array {

auto create() -> Array {
    Array vao{};
    vao.id = GLHelper::createVertexArray();
    return vao;
}

void destroy(Array &vao) noexcept {
    if (vao.id != 0) {
        GLHelper::destroyVertexArray(vao.id);
    }
    vao.id = 0;
    vao.attributeIndex = 0;
    vao.bindingIndex = 0;
}

void bind(const Array &vao) { glBindVertexArray(vao.id); }

void unbind() { glBindVertexArray(0); }

void add_vertex_buffer(Array &vao, const renderer::vertex_buffer::Buffer &vbo,
                       const BufferLayout &layout) {
    GLHelper::attachLayoutToVAO(vao.id, vbo.id, layout, vao.bindingIndex, vao.attributeIndex);
    ++vao.bindingIndex;
}

}  // namespace renderer::vertex_array
