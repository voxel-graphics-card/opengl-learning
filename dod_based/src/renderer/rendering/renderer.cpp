#include "renderer.hpp"

#include "../../core/logging/logger.hpp"

namespace renderer::frame {

void clear_color(const std::array<float, 4> &bgColor) { GLHelper::clearColor(bgColor); }

void draw(const mesh::Mesh &mesh, shader::Program &shader) {
    shader::use(shader);
    shader::set_mat4(shader, "uModel", glm::mat4(1.0F));
    mesh::bind(mesh);

    GLHelper::drawElements(mesh.vao.id, mesh.ebo.id, mesh.primitiveMode, mesh::index_count(mesh));

    mesh::unbind();
}

void draw(const RenderItem &item) {
    if (item.mesh == nullptr || item.shader == nullptr) {
        KWARN("renderer::frame::draw(RenderItem): null mesh or shader");
        return;
    }

    shader::use(*item.shader);
    shader::set_mat4(*item.shader, "uModel", item.model);
    mesh::bind(*item.mesh);

    GLHelper::drawElements(item.mesh->vao.id, item.mesh->ebo.id, item.mesh->primitiveMode,
                           mesh::index_count(*item.mesh));

    mesh::unbind();
}

void draw_items(std::span<const RenderItem> items) {
    for (const RenderItem &item : items) {
        draw(item);
    }
}

}  // namespace renderer::frame
