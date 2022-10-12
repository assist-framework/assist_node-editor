#include <config.h>
#include <imgui.h>

//ImGuiColorEditFlags ImGuiColorEditFlags_RGB;
//ImGuiColorEditFlags ImGuiColorEditFlags_HSV;
//ImGuiColorEditFlags ImGuiColorEditFlags_HEX;

namespace ImGui {

bool IsKeyPressed(int key, bool repeat) {
    return ImGui::IsKeyPressed((ImGuiKey) key,repeat);
}

}
