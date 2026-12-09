#pragma once

#define GLFW_INCLUDE_NONE
#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include "input/input.hpp"

// DOD: window is plain state; lifecycle/input systems operate on it.
namespace platform::window {

struct State {
    GLFWwindow *handle{nullptr};
    GLFWmonitor *monitor{nullptr};
    int width{0};
    int height{0};
    int framebufferWidth{0};
    int framebufferHeight{0};
    int areaX{0};
    int areaY{0};
    int areaW{0};
    int areaH{0};
    input::State input{};
};

[[nodiscard]] auto create(State &window, int width, int height, const char *title) -> bool;
void destroy(State &window) noexcept;

[[nodiscard]] auto should_close(const State &window) -> bool;
void request_close(State &window) noexcept;
void poll_events(const State &window);
void swap_buffers(const State &window);
[[nodiscard]] auto native(const State &window) -> GLFWwindow *;
[[nodiscard]] auto width(const State &window) -> int;
[[nodiscard]] auto height(const State &window) -> int;
[[nodiscard]] auto framebuffer_width(const State &window) -> int;
[[nodiscard]] auto framebuffer_height(const State &window) -> int;

}  // namespace platform::window
