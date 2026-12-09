#pragma once

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <concepts>
#include <utility>

// DOD: GUI is plain state + systems.
namespace ui::gui {

struct Config {
    GLFWwindow *window = nullptr;
    const char *glslVersion = "#version 450 core";
};

struct State {
    bool visible{false};
    bool active{false};
};

[[nodiscard]] auto config_valid(const Config &config) noexcept -> bool;
[[nodiscard]] auto init(State &gui, const Config &config, bool visible) -> bool;
void shutdown(State &gui);

// True only while the GUI is actually rendering and ImGui owns the mouse.
// Checking visibility avoids a stale WantCaptureMouse after the GUI is hidden.
[[nodiscard]] auto captures_mouse(const State &gui) -> bool;

inline void set_visible(State &gui, bool visible) {
    if (gui.active) {
        gui.visible = visible;
    }
}

[[nodiscard]] inline auto visible(const State &gui) -> bool { return gui.visible; }

template <typename... Arg, std::invocable<Arg...> ExternalDraw>
void render(State &gui, ExternalDraw &&drawThis, Arg &&...args) {
    if (!gui.visible || !gui.active) {
        return;
    }

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    std::forward<ExternalDraw>(drawThis)(std::forward<Arg>(args)...);

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

}  // namespace ui::gui
