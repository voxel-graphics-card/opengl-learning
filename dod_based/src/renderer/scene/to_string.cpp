#include "to_string.hpp"

namespace renderer::scene {

auto to_string(const Transform &transform) -> std::string {
    return std::format(
        "Transform(pos=({:.3f}, {:.3f}, {:.3f}), scale=({:.3f}, {:.3f}, {:.3f}))",
        transform.position.x, transform.position.y, transform.position.z, transform.scale.x,
        transform.scale.y, transform.scale.z);
}

}  // namespace renderer::scene
