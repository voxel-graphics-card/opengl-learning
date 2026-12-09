#include "debugging_ui.hpp"

void testFrame(debug_ui_config &config) {
    // newframe called

    ImGui::Begin("Hello, world!");  // Create a window called "Hello, world!" and append into it.

    ImGui::TextUnformatted("This is some useful unformatted text.");    // Display some text (you can use a format strings too)

    if (!config.transformText.empty()) {
        ImGui::Separator();
        ImGui::TextUnformatted(config.transformText.data(),
                               config.transformText.data() + config.transformText.size());
    }

    if (!config.itemText.empty()) {
        ImGui::TextUnformatted(config.itemText.data(),
                               config.itemText.data() + config.itemText.size());
    }

    if (!config.cameraText.empty()) {
        ImGui::TextUnformatted(config.cameraText.data(),
                               config.cameraText.data() + config.cameraText.size());
    }

    ImGui::SliderFloat("font_size", &config.font_scale, 1.0f, 10.0f);

    ImGui::SetWindowFontScale(config.font_scale);

    ImGui::End();

    // render called
}