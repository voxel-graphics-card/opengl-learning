#include "keyboard.hpp"

#include <imgui.h>

#include "../../core/logging/logger.hpp"
#include "../window.hpp"

namespace input::keyboard {

namespace {

[[nodiscard]] auto key_index(int key) noexcept -> std::size_t {
    return static_cast<std::size_t>(key);
}

}  // namespace

auto down(const State &state, int key) noexcept -> bool {
    if (!is_valid(key)) {
        return false;
    }
    return state.held.test(key_index(key));
}

auto up(const State &state, int key) noexcept -> bool {
    if (!is_valid(key)) {
        return false;
    }
    return !state.held.test(key_index(key));
}

auto pressed(const State &state, int key) noexcept -> bool {
    if (!is_valid(key)) {
        return false;
    }
    return state.pressed.test(key_index(key));
}

auto released(const State &state, int key) noexcept -> bool {
    if (!is_valid(key)) {
        return false;
    }
    return state.released.test(key_index(key));
}

auto last_key(const State &state) noexcept -> int { return state.lastKeyPressed; }

void handle_event(State &state, int key, [[maybe_unused]] int scancode, int action,
                  [[maybe_unused]] int mods) noexcept {
    if (!is_valid(key)) {
        return;
    }

    const auto idx = key_index(key);

    // Releases are always processed so a key cannot stay stuck if ImGui takes focus.
    if (action == GLFW_RELEASE) {
        if (state.held.test(idx)) {
            state.held.reset(idx);
            state.released.set(idx);
        } else {
            state.held.reset(idx);
        }
        return;
    }

    // Do not start new gameplay input while ImGui owns the keyboard.
    if (ImGui::GetCurrentContext() != nullptr && ImGui::GetIO().WantCaptureKeyboard) {
        return;
    }

    if (action == GLFW_PRESS) {
        if (!state.held.test(idx)) {
            state.pressed.set(idx);
        }
        state.held.set(idx);
        state.lastKeyPressed = key;
    }

    // GLFW_REPEAT intentionally ignored: held state is authoritative.
}

void end_frame(State &state) noexcept {
    state.pressed.reset();
    state.released.reset();
    state.lastKeyPressed = GLFW_KEY_UNKNOWN;
}

/* void glfw_callback(GLFWwindow *window, int key, int scancode, int action, int mods) {
    auto *currentWindow = static_cast<platform::window::State *>(glfwGetWindowUserPointer(window));
    if (currentWindow == nullptr) {
        KWARN("GLFW window user pointer is null in keyboard glfw_callback");
        return;
    }

    handle_event(currentWindow->input.keyboard, key, scancode, action, mods);
} */

}  // namespace input::keyboard
