#include "to_string.hpp"

namespace renderer::frame {

auto to_string(const RenderItem &item) -> std::string { return std::format("{}", item); }

}  // namespace renderer::frame
