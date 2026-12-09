#include "window.hpp"

#include "../core/logging/logger.hpp"

namespace platform::window {

namespace {

constexpr unsigned int VERSION_MAJOR = 4;
constexpr unsigned int VERSION_MINOR = 5;

void glfw_error_callback(int error, const char *description) {
    KERROR("[GLFW Error] ({}) {}", error, description);
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
    glViewport(0, 0, width, height);
    KINFO("Framebuffer resized: {}x{}", width, height);

    auto *self = static_cast<State *>(glfwGetWindowUserPointer(window));
    if (self != nullptr) {
        int windowWidth{0};
        int windowHeight{0};
        glfwGetWindowSize(window, &windowWidth, &windowHeight);

        self->width = windowWidth;
        self->height = windowHeight;
        self->framebufferWidth = width;
        self->framebufferHeight = height;
    }
}

}  // namespace

auto create(State &window, int width, int height, const char *title) -> bool {
    window = State{};
    window.width = width;
    window.height = height;

    glfwSetErrorCallback(glfw_error_callback);

    if (glfwInit() == GLFW_FALSE) {
        KERROR("GLFW initialization failed");
        return false;
    }
    KINFO("GLFW initialized");

    window.monitor = glfwGetPrimaryMonitor();
    if (window.monitor != nullptr) {
        glfwGetMonitorWorkarea(window.monitor, &window.areaX, &window.areaY, &window.areaW,
                               &window.areaH);
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, VERSION_MAJOR);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, VERSION_MINOR);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);

    window.handle = glfwCreateWindow(window.width, window.height, title, nullptr, nullptr);
    if (window.handle == nullptr) {
        KERROR("Window creation failed");
        glfwTerminate();
        return false;
    }

    if (window.monitor != nullptr && window.areaW > 0 && window.areaH > 0) {
        const int x = window.areaX + ((window.areaW - window.width) / 2);
        const int y = window.areaY + ((window.areaH - window.height) / 2);
        glfwSetWindowPos(window.handle, x, y);
    }

    KINFO("Window created: {}x{}", window.width, window.height);

    glfwMakeContextCurrent(window.handle);
    KINFO("OpenGL context is current");

    if (gladLoadGL(glfwGetProcAddress) == 0) {
        KERROR("GLAD initialization failed");
        glfwDestroyWindow(window.handle);
        glfwTerminate();
        window.handle = nullptr;
        return false;
    }
    KINFO("GLAD initialized");

    glEnable(GL_DEPTH_TEST);

    int framebufferWidth{0};
    int framebufferHeight{0};
    glfwGetFramebufferSize(window.handle, &framebufferWidth, &framebufferHeight);
    window.framebufferWidth = framebufferWidth;
    window.framebufferHeight = framebufferHeight;
    glViewport(0, 0, framebufferWidth, framebufferHeight);

    glfwSetWindowUserPointer(window.handle, &window);
    glfwSetFramebufferSizeCallback(window.handle, framebuffer_size_callback);
    glfwSetKeyCallback(window.handle, input::glfw_key_callback);
    glfwSetCursorPosCallback(window.handle, input::glfw_cursor_position_callback);
    glfwSetMouseButtonCallback(window.handle, input::glfw_mouse_button_callback);
    glfwSetScrollCallback(window.handle, input::glfw_scroll_callback);
    glfwSetCursorEnterCallback(window.handle, input::glfw_cursor_enter_callback);

    double cursorX{0.0};
    double cursorY{0.0};
    glfwGetCursorPos(window.handle, &cursorX, &cursorY);
    input::mouse::init(window.input.mouse, cursorX, cursorY);

    return true;
}

void destroy(State &window) noexcept {
    if (window.handle != nullptr) {
        KINFO("Destroying window {}", glfwGetWindowTitle(window.handle));
        glfwDestroyWindow(window.handle);
        window.handle = nullptr;
        glfwTerminate();
    }
}

auto should_close(const State &window) -> bool {
    return window.handle == nullptr || glfwWindowShouldClose(window.handle) != 0;
}

void request_close(State &window) noexcept {
    if (window.handle != nullptr) {
        glfwSetWindowShouldClose(window.handle, GLFW_TRUE);
    }
}

void poll_events(const State & /*window*/) { glfwPollEvents(); }

void swap_buffers(const State &window) {
    if (window.handle != nullptr) {
        glfwSwapBuffers(window.handle);
    }
}

auto native(const State &window) -> GLFWwindow * { return window.handle; }

auto width(const State &window) -> int { return window.width; }

auto height(const State &window) -> int { return window.height; }

auto framebuffer_width(const State &window) -> int { return window.framebufferWidth; }

auto framebuffer_height(const State &window) -> int { return window.framebufferHeight; }

}  // namespace platform::window
