#pragma once

#include <cstdint>

#include <glm/glm.hpp>

// DOD: the free-fly camera is plain data; the basis and view matrix are derived.
namespace renderer::scene {

struct Camera {
    glm::vec3 position{0.11F, 0.0F, 3.73F};
    glm::vec3 up{0.0F, 1.0F, 0.0F};
    float yaw{0.0F};     // radians, 0 looks toward -Z
    float pitch{0.00F};  // radians, positive looks up
    float fovDegrees{45.0F};
    float nearPlane{0.1F};
    float farPlane{100.0F};
    float moveSpeed{3.0F};
    float boostMultiplier{3.0F};
};

enum class movementDirection : std::uint8_t {
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT,
    UP,
    DOWN,
};

[[nodiscard]] auto forward(const Camera &camera) -> glm::vec3;
[[nodiscard]] auto right(const Camera &camera) -> glm::vec3;
[[nodiscard]] auto view_projection(const Camera &camera, float aspect) -> glm::mat4;

// Systems: the renderer/scene stays independent of input; callers pass deltas.
void look(Camera &camera, double deltaX, double deltaY) noexcept;
void move(Camera &camera, movementDirection direction, float distance) noexcept;
void adjust_speed(Camera &camera, double scrollY) noexcept;
void reset(Camera &camera) noexcept;

}  // namespace renderer::scene
