#pragma once

#include <span>

#include <glm/glm.hpp>

// DOD: transforms are plain data. Systems update them; matrix() converts one
// record into the value the renderer consumes.
namespace renderer::scene {

struct Transform {
    glm::vec3 position{0.0F};
    glm::vec3 rotation{0.0F};
    glm::vec3 scale{1.0F};
};

[[nodiscard]] auto matrix(const Transform &transform) -> glm::mat4;

// Spin every transform around its Y axis.
void update_spin(std::span<Transform> transforms, double time, float radiansPerSecond);

}  // namespace renderer::scene
