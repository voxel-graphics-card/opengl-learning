#pragma once

#include <format>
#include <string>

#include "renderer.hpp"

namespace renderer::frame {

[[nodiscard]] auto to_string(const RenderItem &item) -> std::string;

}  // namespace renderer::frame

template <>
struct std::formatter<renderer::frame::RenderItem> : std::formatter<std::string> {
    auto format(const renderer::frame::RenderItem &item, std::format_context &context) const {
        return std::formatter<std::string>::format(renderer::frame::to_string(item), context);
    }
};
