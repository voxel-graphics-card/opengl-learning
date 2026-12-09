#include "transform.hpp"

#include <glm/gtc/matrix_transform.hpp>

namespace renderer::scene {

auto matrix(const Transform &transform) -> glm::mat4 {
    const glm::mat4 translation = glm::translate(glm::mat4(1.0F), transform.position);

    glm::mat4 rotation = glm::rotate(glm::mat4(1.0F), transform.rotation.y,
                                     glm::vec3{0.0F, 1.0F, 0.0F});
    rotation = glm::rotate(rotation, transform.rotation.x, glm::vec3{1.0F, 0.0F, 0.0F});
    rotation = glm::rotate(rotation, transform.rotation.z, glm::vec3{0.0F, 0.0F, 1.0F});

    const glm::mat4 scale = glm::scale(glm::mat4(1.0F), transform.scale);
    return translation * rotation * scale;
}

void update_spin(std::span<Transform> transforms, double time, float radiansPerSecond) {
    const auto angle = static_cast<float>(time) * radiansPerSecond;
    for (Transform &transform : transforms) {
        transform.rotation.y = angle;
    }
}

}  // namespace renderer::scene
