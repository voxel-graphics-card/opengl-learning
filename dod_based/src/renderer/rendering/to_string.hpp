#pragma once

#include <format>
#include <string>

#include "renderer.hpp"

namespace renderer::frame {

[[nodiscard]] auto to_string(const RenderItem &item) -> std::string;

}  // namespace renderer::frame

template <>
struct std::formatter<renderer::frame::RenderItem> {
    constexpr auto parse(std::format_parse_context &context) { return context.begin(); }

    template <class FormatContext>
    auto format(const renderer::frame::RenderItem &item, FormatContext &context) const {
        auto out = context.out();

        out = std::format_to(out, "RenderItem(meshIndex={}, shaderIndex={}, materialIndex={}",
                             item.meshIndex, item.shaderIndex, item.materialIndex);

        const glm::vec3 translation{item.model[3]};
        const glm::vec3 scale{glm::length(glm::vec3{item.model[0]}),
                              glm::length(glm::vec3{item.model[1]}),
                              glm::length(glm::vec3{item.model[2]})};

        return std::format_to(out,
                              ", pos=({:.3f}, {:.3f}, {:.3f}), scale=({:.3f}, {:.3f}, {:.3f}))",
                              translation.x, translation.y, translation.z, scale.x, scale.y,
                              scale.z);
    }
};
