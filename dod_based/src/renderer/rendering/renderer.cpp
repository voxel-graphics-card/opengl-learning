#include "renderer.hpp"

namespace renderer::frame {

void clear_color(const std::array<float, 4> &bgColor) { GLHelper::clearColor(bgColor); }

void draw(const mesh::Mesh &mesh, shader::Program &shader) {
    shader::use(shader);
    mesh::bind(mesh);

    GLHelper::drawElements(mesh.vao.id, mesh.ebo.id, mesh.primitiveMode, mesh::index_count(mesh));

    mesh::unbind();
}

}  // namespace renderer::frame
