#define GLM_ENABLE_EXPERIMENTAL
#define GLM_FORCE_XYZW_ONLY

#include <glad/gl.h>

#include "core/debugging/debug.hpp"
#include "core/debugging/debugging_ui.hpp"
#include "core/gui/gui_helper.hpp"
#include "core/logging/logger.hpp"
#include "platform/window.hpp"
#include "renderer/mesh/mesh.hpp"
#include "renderer/mesh/vertex.hpp"
#include "renderer/rendering/renderer.hpp"
#include "renderer/rendering/to_string.hpp"
#include "renderer/scene/to_string.hpp"
#include "renderer/scene/transform.hpp"
#include "renderer/shader/shader.hpp"

#include <cstddef>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/string_cast.hpp>

// uncomment to turn off debug
// #define NDEBUG

auto main() -> int {
#ifdef NDEBUG
    Log::setLevel(Log::Level::Info);
#else
    Log::setLevel(Log::Level::Trace);
#endif
    // not really required as we are using set level
    // Log::initFromEnv();

    // KFATAL("Starting OpenGL Learning");
    KERROR("Starting OpenGL Learning");
    KWARN("Starting OpenGL Learning");
    KINFO("Starting OpenGL Learning");
    KDEBUG("Starting OpenGL Learning");
    KTRACE("Starting OpenGL Learning");

    glm::vec4 vec(1.0f, 0.0f, 0.0f, 1.0f);
    auto trans = glm::mat4(1.0f);
    trans = glm::translate(trans, glm::vec3(1.0f, 1.0f, 0.0f));
    KINFO("matrix for trans = glm::translate(trans, glm::vec3(1.0f, 1.0f, 0.0f)), is of length {} "
          "and of values {}",
          trans.length(), glm::to_string(trans));
    vec = trans * vec;
    KINFO("vector for vec = trans * vec, is T({},{},{},{})", vec.x, vec.y, vec.z, vec.w);

    renderer::shader::Program shader{};
    renderer::mesh::Mesh rectangle{};
    platform::window::State window{};
    ui::gui::State gui{};

    try {
        if (!platform::window::create(window, 800, 600, "OpenGL Learning Project")) {
            KERROR("Window initialization failed");
            return 1;
        }
        KINFO("Window and OpenGL context initialized");

        shader = renderer::shader::create("shaders/vertex.vert", "shaders/fragment.frag");

        if (!renderer::shader::valid(shader)) {
            KERROR("Shader program initialization failed");
            renderer::shader::destroy(shader);
            return 1;
        }

        KINFO("Shader program initialized");

        std::vector<MeshVertex> Vertices{
            // (n:even)position   // (n+1:odd)color
            {.Position = glm::vec3{-0.5F, -0.5F, 0.0F},
             .Color =
                 glm::vec3{1.0F, 0.0F, 0.0F} /* , .Normal=glm::vec3{0.0F, 0.0F, 0.0F} */},  // red
            {.Position = glm::vec3{0.5F, -0.5F, 0.0F},
             .Color =
                 glm::vec3{0.0F, 0.0F, 1.0F} /* , .Normal=glm::vec3{0.0F, 0.0F, 0.0F} */},  // blue
            {.Position = glm::vec3{0.5F, 0.5F, 0.0F},
             .Color =
                 glm::vec3{0.0F, 1.0F, 0.0F} /* , .Normal=glm::vec3{0.0F, 0.0F, 0.0F} */},  // green
            {.Position = glm::vec3{-0.5F, 0.5F, 0.0F},
             .Color = glm::vec3{1.0F, 1.0F,
                                0.0F} /* , .Normal=glm::vec3{0.0F, 0.0F, 0.0F} */},  // yellow
        };

        std::vector<unsigned int> Indices{0, 1, 2, 2, 3, 0};

        KINFO("Creating demo mesh");
        rectangle = renderer::mesh::create(Vertices, Indices);

        renderer::frame::clear_color({0.5F, 0.5F, 0.5F, 1.0F});

        // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

        std::vector<renderer::scene::Transform> transforms{
            {.position = glm::vec3{0.0F}, .scale = glm::vec3{1.0F}},
        };

        debug_ui_config debug_config{};

        ui::gui::Config config{};
        config.window = platform::window::native(window);

        double now = 0.0F;
        (void)ui::gui::init(gui, config, false);
        // input reference
        input::State &inputState = window.input;

        std::vector<renderer::frame::RenderItem> renderItems{
            {.mesh = &rectangle, .shader = &shader, .model = glm::mat4(1.0F)},
        };

        KTRACE("Initial {}", transforms.at(0));
        KTRACE("Initial {}", renderItems.at(0));

        std::string transformText;
        std::string itemText;

        while (true) {
            if (platform::window::should_close(window)) {
                break;
            }

            input::begin_frame(inputState);
            platform::window::poll_events(window);

            if (input::keyboard::pressed(inputState.keyboard, GLFW_KEY_ESCAPE)) {
                platform::window::request_close(window);
            } else if (input::keyboard::pressed(inputState.keyboard, GLFW_KEY_G)) {
                ui::gui::set_visible(gui, !ui::gui::visible(gui));
            }

            now = glfwGetTime();

            renderer::scene::update_pulse(transforms, now, 1.0F, 1.5F);
            for (std::size_t i = 0; i < renderItems.size(); ++i) {
                renderItems.at(i).model = renderer::scene::matrix(transforms.at(i));
            }

            if (ui::gui::visible(gui)) {
                transformText = renderer::scene::to_string(transforms.at(0));
                itemText = renderer::frame::to_string(renderItems.at(0));
                debug_config.transformText = transformText;
                debug_config.itemText = itemText;
            }

            renderer::frame::clear(GL_COLOR_BUFFER_BIT, GL_DEPTH_BUFFER_BIT);
            renderer::frame::draw_items(renderItems);
            ui::gui::render(gui, testFrame, debug_config);
            
            input::end_frame(inputState);
            platform::window::swap_buffers(window);
        }
        ui::gui::shutdown(gui);
        renderer::mesh::destroy(rectangle);
        renderer::shader::destroy(shader);
        platform::window::destroy(window);
        KINFO("Application stopped");
    } catch (const std::exception &Err) {
        ui::gui::shutdown(gui);
        renderer::mesh::destroy(rectangle);
        renderer::shader::destroy(shader);
        platform::window::destroy(window);
        KERROR("Error: {}", Err.what());

        return 1;
    }

    return 0;
}
