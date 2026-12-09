#include "mouse.hpp"

namespace input::mouse {

namespace {

[[nodiscard]] auto button_index(int button) noexcept -> std::size_t {
    return static_cast<std::size_t>(button);
}

}  // namespace

auto down(const State &state, int button) noexcept -> bool {
    if (!is_valid(button)) {
        return false;
    }
    return state.held.test(button_index(button));
}

auto pressed(const State &state, int button) noexcept -> bool {
    if (!is_valid(button)) {
        return false;
    }
    return state.pressed.test(button_index(button));
}

auto released(const State &state, int button) noexcept -> bool {
    if (!is_valid(button)) {
        return false;
    }
    return state.released.test(button_index(button));
}

auto delta_x(const State &state) noexcept -> double { return state.deltaX; }

auto delta_y(const State &state) noexcept -> double { return state.deltaY; }

auto scroll_y(const State &state) noexcept -> double { return state.scrollY; }

void init(State &state, double x, double y) noexcept {
    state = State{};
    state.x = x;
    state.y = y;
    state.lastX = x;
    state.lastY = y;
    state.hasLastPosition = true;
}

void begin_frame(State &state) noexcept {
    state.deltaX = 0.0;
    state.deltaY = 0.0;
    state.scrollY = 0.0;
}

void end_frame(State &state) noexcept {
    state.pressed.reset();
    state.released.reset();
}

void handle_cursor_position(State &state, double x, double y) noexcept {
    if (state.hasLastPosition) {
        state.deltaX += x - state.lastX;
        state.deltaY += y - state.lastY;
    }

    state.x = x;
    state.y = y;
    state.lastX = x;
    state.lastY = y;
    state.hasLastPosition = true;
}

void handle_button(State &state, int button, int action) noexcept {
    if (!is_valid(button)) {
        return;
    }

    const auto idx = button_index(button);

    // Releases are always processed so a button cannot stay stuck if focus changes.
    if (action == GLFW_RELEASE) {
        if (state.held.test(idx)) {
            state.held.reset(idx);
            state.released.set(idx);
        } else {
            state.held.reset(idx);
        }
        return;
    }

    if (action == GLFW_PRESS) {
        if (!state.held.test(idx)) {
            state.pressed.set(idx);
        }
        state.held.set(idx);
    }
}

void handle_scroll(State &state, double yOffset) noexcept { state.scrollY += yOffset; }

void handle_cursor_enter(State &state, int entered) noexcept {
    // The cursor can jump when it re-enters the window, so discard the gap.
    if (entered == GLFW_TRUE) {
        state.hasLastPosition = false;
    }
}

}  // namespace input::mouse
