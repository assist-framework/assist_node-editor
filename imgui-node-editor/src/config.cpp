#include <config.h>
#include <imgui.h>

namespace ImGui {

bool IsKeyPressed(int key, bool repeat) {
    return ImGui::IsKeyPressed((ImGuiKey) key,repeat);
}

}
