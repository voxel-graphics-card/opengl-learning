#pragma once

#include <span>

#include <glm/glm.hpp>

// DOD: transforms are plain data. Systems update them; matrix() converts one
// record into the value the renderer consumes.
namespace renderer::scene {

struct Transform {
    glm::vec3 position{0.0F};
    glm::vec3 scale{1.0F};
};

[[nodiscard]] auto matrix(const Transform &transform) -> glm::mat4;

// Pulse every transform's uniform scale between minScale and maxScale.
void update_pulse(std::span<Transform> transforms, double time, float minScale, float maxScale);

}  // namespace renderer::scene
