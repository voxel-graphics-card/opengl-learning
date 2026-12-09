#pragma once

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "keyboard.hpp"
#include "mouse.hpp"

// DOD: top-level input data for a frame. Callback-driven systems latch edges
// when events arrive; frame systems clear one-frame edges after consumption.
namespace input {

struct State {
    keyboard::State keyboard{};
    mouse::State mouse{};
};

// Callback mode: no per-frame polling/reset needed before glfwPollEvents().
// Kept as an explicit frame boundary for the mouse accumulators.
void begin_frame(State &state) noexcept;

// Clears one-frame edge events after systems have consumed them.
void end_frame(State &state) noexcept;

// GLFW callback adapters. Expect glfwSetWindowUserPointer(window, platform::window::State*).
void glfw_key_callback(GLFWwindow *window, int key, int scancode, int action, int mods);
void glfw_cursor_position_callback(GLFWwindow *window, double x, double y);
void glfw_mouse_button_callback(GLFWwindow *window, int button, int action, int mods);
void glfw_scroll_callback(GLFWwindow *window, double xOffset, double yOffset);
void glfw_cursor_enter_callback(GLFWwindow *window, int entered);

}  // namespace input
