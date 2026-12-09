#include "input.hpp"

#include "../../core/logging/logger.hpp"
#include "../window.hpp"

namespace input {

namespace {

[[nodiscard]] auto window_state(GLFWwindow *window) -> platform::window::State * {
    auto *state = static_cast<platform::window::State *>(glfwGetWindowUserPointer(window));
    if (state == nullptr) {
        KWARN("GLFW window user pointer is null in input callback");
    }
    return state;
}

}  // namespace

void begin_frame(State &state) noexcept { mouse::begin_frame(state.mouse); }

void end_frame(State &state) noexcept {
    keyboard::end_frame(state.keyboard);
    mouse::end_frame(state.mouse);
}

void glfw_key_callback(GLFWwindow *window, int key, int scancode, int action, int mods) {
    auto *currentWindow = window_state(window);
    if (currentWindow == nullptr) {
        return;
    }

    keyboard::handle_event(currentWindow->input.keyboard, key, scancode, action, mods);
}

void glfw_cursor_position_callback(GLFWwindow *window, double x, double y) {
    auto *currentWindow = window_state(window);
    if (currentWindow == nullptr) {
        return;
    }

    mouse::handle_cursor_position(currentWindow->input.mouse, x, y);
}

void glfw_mouse_button_callback(GLFWwindow *window, int button, int action,
                                [[maybe_unused]] int mods) {
    auto *currentWindow = window_state(window);
    if (currentWindow == nullptr) {
        return;
    }

    mouse::handle_button(currentWindow->input.mouse, button, action);
}

void glfw_scroll_callback(GLFWwindow *window, [[maybe_unused]] double xOffset, double yOffset) {
    auto *currentWindow = window_state(window);
    if (currentWindow == nullptr) {
        return;
    }

    mouse::handle_scroll(currentWindow->input.mouse, yOffset);
}

void glfw_cursor_enter_callback(GLFWwindow *window, int entered) {
    auto *currentWindow = window_state(window);
    if (currentWindow == nullptr) {
        return;
    }

    mouse::handle_cursor_enter(currentWindow->input.mouse, entered);
}

}  // namespace input
