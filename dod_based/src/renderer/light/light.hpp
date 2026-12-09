#pragma once

#include <cstdint>

#include <glm/glm.hpp>

// DOD: lights are plain data uploaded as a uniform array. The shader supports at
// most MAX_LIGHTS entries; keep this constant in sync with fragment.frag.
namespace renderer::light {

inline constexpr int MAX_LIGHTS = 4;

enum class Type : std::uint8_t {
    Directional,
    Point,
};

struct Light {
    Type type{Type::Directional};
    glm::vec3 position{0.0F};   // point lights only
    glm::vec3 direction{-0.5F, -0.5F, -0.7F};  // direction the rays travel
    glm::vec3 color{1.0F};
    float intensity{1.0F};
};

}  // namespace renderer::light
