#include "to_string.hpp"

namespace renderer::frame {

auto to_string(const RenderItem &item) -> std::string {
    const std::string meshText =
        item.mesh != nullptr
            ? std::format("mesh(vao={}, vbo={}, ebo={}, indices={})", item.mesh->vao.id,
                          item.mesh->vbo.id, item.mesh->ebo.id, mesh::index_count(*item.mesh))
            : "mesh(null)";

    const std::string shaderText = item.shader != nullptr
                                       ? std::format("shader(id={})", item.shader->id)
                                       : "shader(null)";

    const glm::vec3 translation{item.model[3]};
    const glm::vec3 scale{glm::length(glm::vec3{item.model[0]}),
                          glm::length(glm::vec3{item.model[1]}),
                          glm::length(glm::vec3{item.model[2]})};

    return std::format("RenderItem({}, {}, pos=({:.3f}, {:.3f}, {:.3f}), "
                       "scale=({:.3f}, {:.3f}, {:.3f}))",
                       meshText, shaderText, translation.x, translation.y, translation.z, scale.x,
                       scale.y, scale.z);
}

}  // namespace renderer::frame
