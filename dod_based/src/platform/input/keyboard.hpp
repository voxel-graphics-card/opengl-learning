#pragma once

#include <bitset>
#include <cstddef>
#include <utility>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

// DOD note: keyboard input is plain data. Systems/functions operate on this
// state; the struct itself has no behavior. Bitsets pack key flags tightly
// (1 bit per key) and still support fast test/set/reset.
namespace input::keyboard {

struct State {
    static constexpr std::size_t MAX_KEYS = GLFW_KEY_LAST + 1;

    int lastKeyPressed{GLFW_KEY_UNKNOWN};
    std::bitset<MAX_KEYS> held{};      // set while key is physically down
    std::bitset<MAX_KEYS> pressed{};   // set only on press frame
    std::bitset<MAX_KEYS> released{};  // set only on release frame
};

[[nodiscard]] constexpr auto is_valid(int key) noexcept -> bool {
    return key >= 0 && std::cmp_less(key, State::MAX_KEYS);
}

[[nodiscard]] auto down(const State &state, int key) noexcept -> bool;
[[nodiscard]] auto up(const State &state, int key) noexcept -> bool;
[[nodiscard]] auto pressed(const State &state, int key) noexcept -> bool;
[[nodiscard]] auto released(const State &state, int key) noexcept -> bool;
[[nodiscard]] auto last_key(const State &state) noexcept -> int;

// Event system: call from GLFW callback / input pump. Updates held + edge arrays.
void handle_event(State &state, int key, int scancode, int action, int mods) noexcept;

// Frame system: clear one-frame edge events after all systems have consumed them.
void end_frame(State &state) noexcept;

// GLFW key callback adapter. Expects glfwSetWindowUserPointer(window, WindowState*).
// void glfw_callback(GLFWwindow *window, int key, int scancode, int action, int mods);

}  // namespace input::keyboard
