#include "gui_helper.hpp"

#include "../logging/logger.hpp"

namespace ui::gui {

auto config_valid(const Config &config) noexcept -> bool {
    return config.window != nullptr && config.glslVersion != nullptr && config.glslVersion[0] != '\0';
}

auto init(State &gui, const Config &config, bool visible) -> bool {
    if (!config_valid(config)) {
        KFATAL("given config is not valid");
        gui.active = false;
        gui.visible = false;
        return false;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags = ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(config.window, true);
    ImGui_ImplOpenGL3_Init(config.glslVersion);

    gui.active = true;
    gui.visible = visible;
    return true;
}

void shutdown(State &gui) {
    if (!gui.active) {
        return;
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    gui.active = false;
    gui.visible = false;
}

auto captures_mouse(const State &gui) -> bool {
    return gui.active && gui.visible && ImGui::GetCurrentContext() != nullptr &&
           ImGui::GetIO().WantCaptureMouse;
}

}  // namespace ui::gui
