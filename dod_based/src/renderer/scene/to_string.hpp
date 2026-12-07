#pragma once

#include <format>
#include <string>

#include "transform.hpp"

namespace renderer::scene {

[[nodiscard]] auto to_string(const Transform &transform) -> std::string;

}  // namespace renderer::scene

template <>
struct std::formatter<renderer::scene::Transform> : std::formatter<std::string> {
    auto format(const renderer::scene::Transform &transform,
                std::format_context &context) const {
        return std::formatter<std::string>::format(renderer::scene::to_string(transform), context);
    }
};
