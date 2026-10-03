#include <assist/visual/menu/SelectionMenu.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/Utils.h>
#include <algorithm>

namespace assist::visual::menu {
namespace {

bool editVec2(const char* label, Params<Vec2d>& param, float speed = 1.0f) {
    const Vec2d value = param.getValue();
    float v[2] = {static_cast<float>(value[0]), static_cast<float>(value[1])};
    if (!ImGui::DragFloat2(label, v, speed)) return false;
    param.setValue(Vec2d(v[0], v[1]));
    return true;
}

void drawFrameParameters(BaseNodeGui* gui) {
    if (!gui) return;

    bool visible = gui->p_visible.getValue();
    if (ImGui::Checkbox("Visible", &visible)) gui->p_visible.setValue(visible);

    editVec2("Position", gui->p_position);
    editVec2("Size", gui->p_size);

    std::string tag = gui->p_tag.getValue();
    if (ImGui::InputText("Tag", &tag)) gui->p_tag.setValue(tag);

    static const char* layouts[] = {"No layout", "Child canvas", "Tree root", "Tree branch", "Tree leaf"};
    unsigned layout = gui->p_layout.getValue();
    int layoutIndex = static_cast<int>(std::min<unsigned>(layout, 4u));
    if (ImGui::Combo("Layout", &layoutIndex, layouts, 5))
        gui->p_layout.setValue(static_cast<unsigned>(layoutIndex));

    if (auto* expandable = dynamic_cast<ExpandableNodeGui*>(gui)) {
        bool expanded = expandable->isExpanded();
        if (ImGui::Checkbox("Expanded", &expanded)) {
            if (expanded) expandable->expand();
            else expandable->shrink();
        }
    }

    if (ImGui::TreeNodeEx("Projection positions", ImGuiTreeNodeFlags_DefaultOpen)) {
        bool dataInit = gui->p_data_position_initialized.getValue();
        if (ImGui::Checkbox("Data initialized", &dataInit))
            gui->p_data_position_initialized.setValue(dataInit);
        editVec2("Data position", gui->p_data_position);

        bool signalInit = gui->p_signal_position_initialized.getValue();
        if (ImGui::Checkbox("Signals initialized", &signalInit))
            gui->p_signal_position_initialized.setValue(signalInit);
        editVec2("Signals position", gui->p_signal_position);
        ImGui::TreePop();
    }

    const Vec2d absolute = gui->get_absolute_position();
    ImGui::TextDisabled("Absolute: %.1f, %.1f", absolute[0], absolute[1]);
    ImGui::TextDisabled("Header: %.1f x %.1f", gui->getHeaderSize()[0], gui->getHeaderSize()[1]);
}

} // namespace

void SelectionMenu::draw(BaseNodeViewer * fw) {
    std::vector<ed::NodeId> selectedNodes;
    selectedNodes.resize(ed::GetSelectedObjectCount());
    int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
    selectedNodes.resize(nodeCount);

    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(ImGui::GetWindowSize().x, ImGui::GetTextLineHeight()),
            ImColor(100,200,100), ImGui::GetTextLineHeight() * 0.25f);

    ImGui::Spacing(); ImGui::SameLine();
    ImGui::TextUnformatted("Selection");

    for (auto it = selectedNodes.cbegin(); it != selectedNodes.cend(); ++it) {
        NodeActionGui * actiongui = (*it).AsPointer<NodeActionGui>();
        if (!actiongui) continue;
        auto* gui = dynamic_cast<BaseNodeGui*>(actiongui);

        ImGui::PushID(actiongui);
        if (gui) ImGui::TextDisabled("%s", gui->getName());
        if (ImGui::BeginTabBar("##SelectionDetails", ImGuiTabBarFlags_None)) {
            if (ImGui::BeginTabItem("Data")) {
                // Keep the historical lower inspector: model/data values are
                // rendered by the same TreeViewFactory path as before.
                actiongui->drawTreeMenu(fw);
                ImGui::EndTabItem();
            }
            if (gui && ImGui::BeginTabItem("Frame")) {
                // Editor-only/persistent presentation state is intentionally
                // separate from model data.
                drawFrameParameters(gui);
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
        ImGui::PopID();
    }
}

//Force id to 0 to show first
int selection_menu = 0; // merged into NavigationMenu

}
