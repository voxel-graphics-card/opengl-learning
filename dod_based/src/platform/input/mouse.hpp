#pragma once

#include <bitset>
#include <cstddef>
#include <utility>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

// DOD: mouse input is plain data. Callbacks latch buttons and accumulate
// per-frame movement; frame systems reset the per-frame values.
namespace input::mouse {

struct State {
    static constexpr std::size_t MAX_BUTTONS = GLFW_MOUSE_BUTTON_LAST + 1;

    std::bitset<MAX_BUTTONS> held{};
    std::bitset<MAX_BUTTONS> pressed{};
    std::bitset<MAX_BUTTONS> released{};

    double x{0.0};
    double y{0.0};
    double deltaX{0.0};
    double deltaY{0.0};
    double scrollY{0.0};
    double lastX{0.0};
    double lastY{0.0};
    bool hasLastPosition{false};
};

[[nodiscard]] constexpr auto is_valid(int button) noexcept -> bool {
    return button >= 0 && std::cmp_less(button, State::MAX_BUTTONS);
}

[[nodiscard]] auto down(const State &state, int button) noexcept -> bool;
[[nodiscard]] auto pressed(const State &state, int button) noexcept -> bool;
[[nodiscard]] auto released(const State &state, int button) noexcept -> bool;
[[nodiscard]] auto delta_x(const State &state) noexcept -> double;
[[nodiscard]] auto delta_y(const State &state) noexcept -> double;
[[nodiscard]] auto scroll_y(const State &state) noexcept -> double;

// Seed the cursor position so the first movement does not jump.
void init(State &state, double x, double y) noexcept;

// Reset accumulated per-frame movement before polling events.
void begin_frame(State &state) noexcept;

// Clear one-frame button edges after systems have consumed them.
void end_frame(State &state) noexcept;

void handle_cursor_position(State &state, double x, double y) noexcept;
void handle_button(State &state, int button, int action) noexcept;
void handle_scroll(State &state, double yOffset) noexcept;
void handle_cursor_enter(State &state, int entered) noexcept;

}  // namespace input::mouse
