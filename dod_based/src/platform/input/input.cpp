#include "input.hpp"

#include "../../core/logging/logger.hpp"
#include "../window.hpp"

namespace input {

// A big fat lie.
void begin_frame(State & /*state*/) noexcept {
    // Callback-driven keyboard input: edges are latched in glfw_key_callback.
}

void end_frame(State &state) noexcept { keyboard::end_frame(state.keyboard); }

void glfw_key_callback(GLFWwindow *window, int key, int scancode, int action, int mods) {
    auto *currentWindow =
        static_cast<platform::window::State *>(glfwGetWindowUserPointer(window));
    if (currentWindow == nullptr) {
        KWARN("GLFW window user pointer is null in input::glfw_key_callback");
        return;
    }

    keyboard::handle_event(currentWindow->input.keyboard, key, scancode, action, mods);
}

}  // namespace input
