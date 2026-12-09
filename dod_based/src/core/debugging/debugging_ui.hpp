#pragma once

#include <string_view>

#include "../gui/gui_helper.hpp"

struct debug_ui_config {
    float font_scale = 1.0f;
    std::string_view transformText{};
    std::string_view itemText{};
    std::string_view cameraText{};
};

void testFrame(debug_ui_config &config);