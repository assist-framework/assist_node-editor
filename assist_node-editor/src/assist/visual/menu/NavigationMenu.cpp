#include <assist/visual/menu/NavigationMenu.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/NodeView.h>

namespace assist::visual::menu {

NavigationMenu::NavigationMenu() {
    memset(m_filter,0,256);
}

void NavigationMenu::draw(NodeView * view) {
        ImGui::Checkbox("Save view",view->get_save_view());
        ImGui::Checkbox("Show Signals",view->get_show_signals());ImGui::SameLine();
        ImGui::Checkbox("Show Data",view->get_show_data_links());
        ImGui::Checkbox("Show Tasks",view->get_show_tasks());
        ImGui::Checkbox("Show Widget",view->get_show_widget());

        if(ImGui::Button("Fit View")) {
            ed::NavigateToContent();
        }

        ImGui::SameLine();
        if(ImGui::Button("Fit selection")) {
    //            m_reset_view_later = 1;
            ed::NavigateToSelection(true);
        }

        ImGui::Separator();
        ImGui::Separator();


    ImGui::InputText("Filter", m_filter, 256);
    auto filter = to_lower(m_filter);

//    double paneWidth = ImGui::GetWindowSize().x;

//    ImGui::GetWindowDrawList()->AddRectFilled(
//            ImGui::GetCursorScreenPos(),
//            ImGui::GetCursorScreenPos() + ImVec2(paneWidth, ImGui::GetTextLineHeight()),
//            ImColor(100,000,100), ImGui::GetTextLineHeight() * 0.25f);

    if (filter.size()) ImGui::SetNextItemOpen(true);

    ImGui::Spacing(); ImGui::SameLine();
//    if (ImGui::TreeNode("Nodes")) {
        bool fit_to_new_selection = false;
        core::Context * root = core::Context::getRootContext();
        for (auto it = root->getNodes().cbegin(); it != root->getNodes().cend(); ++it) {
            if (!filter.empty()) {
                auto match = to_lower(it->second->getName()).find(filter) != std::string::npos ||
                             to_lower(it->second->getClassName()).find(filter) != std::string::npos ||
                             std::to_string(it->first).find(filter) != std::string::npos;
                if (! match) continue;
            }

            BaseNodeGui::SPtr gui = it->second->internalData().get<BaseNodeGui>();
            if (gui) {
                if (! gui->isInContext(view->getContextId())) continue;

                bool selected = ed::IsNodeSelected(gui->getId());
                if (ImGui::Selectable(it->second->getName().c_str(), selected)) {
                    if (!selected) fit_to_new_selection = true;
                    ed::SelectNode(gui->getId());
                }
            }
        }

//        for (auto it = root->getTasks().cbegin(); it != root->getTasks().cend(); ++it) {
//            if (!filter.empty()) {
//                auto match = to_lower((*it)->getName()).find(filter) != std::string::npos ||
//                             to_lower((*it)->getClassName()).find(filter) != std::string::npos ||
//                             std::to_string((*it)->getId()).find(filter) != std::string::npos;
//                if (! match) continue;
//            }

//            NodeTaskGui::SPtr gui = (*it)->internalData().get<BaseNodeGui,NodeTaskGui>();
//            if (gui) {
//                if (! gui->isInContext(view->getContextId())) continue;

//                bool selected = ed::IsNodeSelected(gui->getId());
//                if (ImGui::Selectable((*it)->getName().c_str(), selected)) {
//                    if (!selected) fit_to_new_selection = true;
//                    ed::SelectNode(gui->getId());
//                }
//            }
//        }


//        ImGui::TreePop();

        if (fit_to_new_selection) {
            ed::NavigateToSelection();
        }
//    } else {
//        memset(m_filter,0,256);
//    }
}

//Force id to 1 to show in second
int navigation_menu = MenuNodeView::addMenu<NavigationMenu>(1);

}
