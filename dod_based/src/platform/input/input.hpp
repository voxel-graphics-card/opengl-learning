#pragma once

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "keyboard.hpp"

// DOD: top-level input data for a frame. Callback-driven systems latch edges
// when events arrive; frame systems clear one-frame edges after consumption.
namespace input {

struct State {
    keyboard::State keyboard{};
};

// Callback mode: no per-frame polling/reset needed before glfwPollEvents().
// Kept as an explicit frame boundary for future input sources (mouse, etc.).
void begin_frame(State &state) noexcept;

// Clears one-frame edge events after systems have consumed them.
void end_frame(State &state) noexcept;

// GLFW key callback adapter. Expects glfwSetWindowUserPointer(window, platform::window::State*).
void glfw_key_callback(GLFWwindow *window, int key, int scancode, int action, int mods);

}  // namespace input