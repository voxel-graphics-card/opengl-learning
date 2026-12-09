#pragma once

#include <format>
#include <string>

#include "camera.hpp"
#include "transform.hpp"

namespace renderer::scene {

[[nodiscard]] auto to_string(const Transform &transform) -> std::string;
[[nodiscard]] auto to_string(const Camera &camera) -> std::string;

}  // namespace renderer::scene

template <>
struct std::formatter<renderer::scene::Transform> {
    constexpr auto parse(std::format_parse_context &context) { return context.begin(); }

    template <class FormatContext>
    auto format(const renderer::scene::Transform &transform, FormatContext &context) const {
        return std::format_to(
            context.out(),
            "Transform(pos=({:.3f}, {:.3f}, {:.3f}), rot=({:.3f}, {:.3f}, {:.3f}), "
            "scale=({:.3f}, {:.3f}, {:.3f}))",
            transform.position.x, transform.position.y, transform.position.z, transform.rotation.x,
            transform.rotation.y, transform.rotation.z, transform.scale.x, transform.scale.y,
            transform.scale.z);
    }
};

template <>
struct std::formatter<renderer::scene::Camera> {
    constexpr auto parse(std::format_parse_context &context) { return context.begin(); }

    template <class FormatContext>
    auto format(const renderer::scene::Camera &camera, FormatContext &context) const {
        return std::format_to(
            context.out(),
            "Camera(position=({:.2f}, {:.2f}, {:.2f}), yaw={:.2f}, pitch={:.2f}, speed={:.2f})",
            camera.position.x, camera.position.y, camera.position.z, camera.yaw, camera.pitch,
            camera.moveSpeed);
    }
};
