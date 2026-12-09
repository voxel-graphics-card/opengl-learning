#include "to_string.hpp"

namespace renderer::scene {

auto to_string(const Transform &transform) -> std::string { return std::format("{}", transform); }

auto to_string(const Camera &camera) -> std::string { return std::format("{}", camera); }

}  // namespace renderer::scene
