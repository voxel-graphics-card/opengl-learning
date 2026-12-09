#include <glad/gl.h>

#include "core/debugging/debugging_ui.hpp"
#include "core/gui/gui_helper.hpp"
#include "core/logging/logger.hpp"
#include "platform/window.hpp"
#include "renderer/rendering/renderer.hpp"
#include "renderer/rendering/to_string.hpp"
#include "renderer/scene/scene.hpp"
#include "renderer/scene/to_string.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <string>

namespace {

// Clamp huge frame gaps (window drag, breakpoint) so the spin never jumps.
constexpr double MAX_FRAME_DELTA = 0.1;

void set_log_level() {
#ifdef NDEBUG
    Log::setLevel(Log::Level::Info);
#else
    Log::setLevel(Log::Level::Debug);
#endif
}

// Order matters: both ImGui and the scene own GL resources. Every destroy
// call is safe on partially initialized state, so this also runs on early
// failure and exception paths.
void teardown(ui::gui::State &gui, renderer::scene::Scene &scene,
              platform::window::State &window) {
    ui::gui::shutdown(gui);
    renderer::scene::destroy(scene);
    platform::window::destroy(window);
}

// Translate raw input into camera systems. The renderer stays independent of
// GLFW, and ImGui gets first claim on the mouse.
void update_camera(renderer::scene::Camera &camera, const input::State &inputState,
                   bool guiCapturesMouse, float deltaTime) {
    const input::keyboard::State &keyboard = inputState.keyboard;
    const input::mouse::State &mouse = inputState.mouse;

    const bool looking = !guiCapturesMouse &&
                         (input::mouse::down(mouse, GLFW_MOUSE_BUTTON_LEFT) ||
                          input::mouse::down(mouse, GLFW_MOUSE_BUTTON_RIGHT));
    if (looking) {
        renderer::scene::look(camera, input::mouse::delta_x(mouse), input::mouse::delta_y(mouse));
    }

    const double scroll = input::mouse::scroll_y(mouse);
    if (!guiCapturesMouse && scroll != 0.0) {
        renderer::scene::adjust_speed(camera, scroll);
    }

    const int forwardAxis = (input::keyboard::down(keyboard, GLFW_KEY_W) ? 1 : 0) -
                            (input::keyboard::down(keyboard, GLFW_KEY_S) ? 1 : 0);
    const int rightAxis = (input::keyboard::down(keyboard, GLFW_KEY_D) ? 1 : 0) -
                          (input::keyboard::down(keyboard, GLFW_KEY_A) ? 1 : 0);
    const int upAxis = (input::keyboard::down(keyboard, GLFW_KEY_E) ? 1 : 0) -
                       (input::keyboard::down(keyboard, GLFW_KEY_Q) ? 1 : 0);

    const int activeAxes = (forwardAxis != 0 ? 1 : 0) + (rightAxis != 0 ? 1 : 0) +
                           (upAxis != 0 ? 1 : 0);
    if (activeAxes == 0) {
        return;
    }

    const bool boosting = input::keyboard::down(keyboard, GLFW_KEY_LEFT_SHIFT) ||
                          input::keyboard::down(keyboard, GLFW_KEY_RIGHT_SHIFT);
    const float speed = camera.moveSpeed * (boosting ? camera.boostMultiplier : 1.0F);
    // forward/right/up are orthonormal, so dividing by sqrt(n) keeps diagonals
    // from being faster than a single axis.
    const float step = speed * deltaTime / std::sqrt(static_cast<float>(activeAxes));

    if (forwardAxis > 0) {
        renderer::scene::move(camera, renderer::scene::movementDirection::FORWARD, step);
    } else if (forwardAxis < 0) {
        renderer::scene::move(camera, renderer::scene::movementDirection::BACKWARD, step);
    }
    if (rightAxis > 0) {
        renderer::scene::move(camera, renderer::scene::movementDirection::RIGHT, step);
    } else if (rightAxis < 0) {
        renderer::scene::move(camera, renderer::scene::movementDirection::LEFT, step);
    }
    if (upAxis > 0) {
        renderer::scene::move(camera, renderer::scene::movementDirection::UP, step);
    } else if (upAxis < 0) {
        renderer::scene::move(camera, renderer::scene::movementDirection::DOWN, step);
    }
}

// The framebuffer is the right size for projection on HiDPI displays.
auto framebuffer_aspect(const platform::window::State &window) -> float {
    const int height = platform::window::framebuffer_height(window);
    if (height <= 0) {
        return 1.0F;
    }
    return static_cast<float>(platform::window::framebuffer_width(window)) /
           static_cast<float>(height);
}

}  // namespace

auto main() -> int {
    set_log_level();
    KINFO("Starting OpenGL Learning");

    platform::window::State window{};
    ui::gui::State gui{};
    renderer::scene::Scene scene{};

    try {
        if (!platform::window::create(window, 800, 600, "OpenGL Learning Project")) {
            KERROR("Window initialization failed");
            teardown(gui, scene, window);
            return 1;
        }
        KINFO("Window and OpenGL context initialized");

        if (!renderer::scene::create(scene)) {
            KERROR("Scene initialization failed");
            teardown(gui, scene, window);
            return 1;
        }

        renderer::frame::clear_color({0.5F, 0.5F, 0.5F, 1.0F});

        debug_ui_config debugConfig{};
        ui::gui::Config guiConfig{};
        guiConfig.window = platform::window::native(window);
        (void)ui::gui::init(gui, guiConfig, false);

        input::State &inputState = window.input;

        for (std::size_t i = 0; i < scene.transforms.size(); ++i) {
            KTRACE("Initial transform[{}] {}", i, scene.transforms.at(i));
        }
        for (std::size_t i = 0; i < scene.renderItems.size(); ++i) {
            KTRACE("Initial item[{}] {}", i, scene.renderItems.at(i));
        }

        std::string transformText;
        std::string itemText;
        std::string cameraText;

        bool paused = false;
        double previousTime = glfwGetTime();
        double spinTime = 0.0;
        double elapsedTime = 0.0;

        while (!platform::window::should_close(window)) {
            input::begin_frame(inputState);
            platform::window::poll_events(window);

            const double now = glfwGetTime();
            const double rawDt = now - previousTime;
            const auto dt = static_cast<float>(std::clamp(rawDt, 0.0, MAX_FRAME_DELTA));
            previousTime = now;
            elapsedTime += rawDt;

            if (input::keyboard::pressed(inputState.keyboard, GLFW_KEY_ESCAPE)) {
                platform::window::request_close(window);
            } else if (input::keyboard::pressed(inputState.keyboard, GLFW_KEY_G)) {
                ui::gui::set_visible(gui, !ui::gui::visible(gui));
            }

            if (input::keyboard::pressed(inputState.keyboard, GLFW_KEY_SPACE)) {
                paused = !paused;
            }
            if (input::keyboard::pressed(inputState.keyboard, GLFW_KEY_R)) {
                renderer::scene::reset(scene.camera);
            }

            update_camera(scene.camera, inputState, ui::gui::captures_mouse(gui), dt);

            if (!paused) {
                spinTime += static_cast<double>(dt);
            }
            renderer::scene::update(scene, spinTime);

            if (ui::gui::visible(gui)) {
                transformText = renderer::scene::to_string(scene.transforms.at(0));
                itemText = renderer::frame::to_string(scene.renderItems.at(0));
                cameraText = renderer::scene::to_string(scene.camera);
                debugConfig.transformText = transformText;
                debugConfig.itemText = itemText;
                debugConfig.cameraText = cameraText;
            }

            renderer::frame::clear(GL_COLOR_BUFFER_BIT, GL_DEPTH_BUFFER_BIT);
            renderer::scene::draw(scene, framebuffer_aspect(window));
            ui::gui::render(gui, testFrame, debugConfig);

            input::end_frame(inputState);
            platform::window::swap_buffers(window);
        }

        teardown(gui, scene, window);
        KINFO("Application stopped after {:.2} seconds", elapsedTime);
    } catch (const std::exception &error) {
        teardown(gui, scene, window);
        KERROR("Error: {}", error.what());
        return 1;
    }

    return 0;
}
