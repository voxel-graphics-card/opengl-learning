#include "camera.hpp"

#include <algorithm>
#include <cmath>

#include <glm/gtc/matrix_transform.hpp>

namespace renderer::scene {

namespace {

constexpr float LOOK_SENSITIVITY = 0.005F;
constexpr float MAX_PITCH = 1.55F;  // just below 90 degrees
constexpr float MIN_MOVE_SPEED = 0.5F;
constexpr float MAX_MOVE_SPEED = 50.0F;
constexpr float SPEED_STEP = 1.15F;

}  // namespace

auto forward(const Camera &camera) -> glm::vec3 {
    const float cosPitch = std::cos(camera.pitch);
    return glm::vec3{-cosPitch * std::sin(camera.yaw), std::sin(camera.pitch),
                     -cosPitch * std::cos(camera.yaw)};
}

auto right(const Camera &camera) -> glm::vec3 {
    return glm::normalize(glm::cross(forward(camera), camera.up));
}

auto view_projection(const Camera &camera, float aspect) -> glm::mat4 {
    const float safeAspect = aspect > 0.0F ? aspect : 1.0F;
    const glm::mat4 projection = glm::perspective(
        glm::radians(camera.fovDegrees), safeAspect, camera.nearPlane, camera.farPlane);
    const glm::mat4 view =
        glm::lookAt(camera.position, camera.position + forward(camera), camera.up);
    return projection * view;
}

void look(Camera &camera, double deltaX, double deltaY) noexcept {
    camera.yaw -= static_cast<float>(deltaX) * LOOK_SENSITIVITY;
    // Screen Y grows downward, so dragging down (deltaY > 0) looks down.
    camera.pitch = std::clamp(camera.pitch - (static_cast<float>(deltaY) * LOOK_SENSITIVITY),
                              -MAX_PITCH, MAX_PITCH);
}

void move(Camera &camera, movementDirection direction, float distance) noexcept {
    switch (direction) {
    case movementDirection::FORWARD:
        camera.position += forward(camera) * distance;
        break;
    case movementDirection::BACKWARD:
        camera.position -= forward(camera) * distance;
        break;
    case movementDirection::RIGHT:
        camera.position += right(camera) * distance;
        break;
    case movementDirection::LEFT:
        camera.position -= right(camera) * distance;
        break;
    case movementDirection::UP:
        camera.position += camera.up * distance;
        break;
    case movementDirection::DOWN:
        camera.position -= camera.up * distance;
        break;
    }
}

void adjust_speed(Camera &camera, double scrollY) noexcept {
    const float factor = std::pow(SPEED_STEP, static_cast<float>(scrollY));
    camera.moveSpeed = std::clamp(camera.moveSpeed * factor, MIN_MOVE_SPEED, MAX_MOVE_SPEED);
}

void reset(Camera &camera) noexcept { camera = Camera{}; }

}  // namespace renderer::scene
