#include "transform.hpp"

#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

namespace renderer::scene {

auto matrix(const Transform &transform) -> glm::mat4 {
    const glm::mat4 translation = glm::translate(glm::mat4(1.0F), transform.position);
    const glm::mat4 scale = glm::scale(glm::mat4(1.0F), transform.scale);
    return translation * scale;
}

void update_pulse(std::span<Transform> transforms, double time, float minScale, float maxScale) {
    const double pulse = (std::sin(time) + 1.0) * 0.5;
    const float scale = std::lerp(minScale, maxScale, static_cast<float>(pulse));

    for (Transform &transform : transforms) {
        transform.scale = glm::vec3{scale};
    }
}

}  // namespace renderer::scene
