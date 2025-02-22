#include <assist/visual/menu/SelectionMenu.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/NodeView.h>

namespace assist::visual::menu {

void SelectionMenu::draw(NodeView * fw) {
    std::vector<ed::NodeId> selectedNodes;
    selectedNodes.resize(ed::GetSelectedObjectCount());
    int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
    selectedNodes.resize(nodeCount);

//    if (nodeCount>1) return;
//        memset(m_filter,0,256);

    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(ImGui::GetWindowSize().x, ImGui::GetTextLineHeight()),
            ImColor(100,200,100), ImGui::GetTextLineHeight() * 0.25f);

    ImGui::Spacing(); ImGui::SameLine();
    ImGui::TextUnformatted("Selection");

    for (auto it = selectedNodes.cbegin(); it != selectedNodes.cend(); ++it) {
        NodeActionGui * actiongui = (*it).AsPointer<NodeActionGui>();
        if (!actiongui) continue;
        auto *nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
        if (!nodegui) continue;

        if (ImGui::TreeNodeEx(nodegui->getName().c_str(),ImGuiTreeNodeFlags_DefaultOpen)) {
            nodegui->drawTreeMenu(fw);
            ImGui::TreePop();
        }

            // WidgetNodeConfig config(nodegui->getNode());
            // config.draw(0,0);

//        ImGui::PopID();
    }
}

//Force id to 0 to show first
int selection_menu = MenuNodeView::addMenu<SelectionMenu>(0);

}
