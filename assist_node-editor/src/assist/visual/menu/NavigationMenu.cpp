#include <assist/visual/menu/NavigationMenu.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/NodeView.h>

namespace assist::visual::menu {

NavigationMenu::NavigationMenu() {
    memset(m_filter,0,256);
}

bool NavigationMenu::match_filter(core::BaseNode::SPtr node, const std::string & filter) {
    if (filter.empty()) return true;


    if (auto g = std::dynamic_pointer_cast<core::GroupNode>(node)) {
        std::set<core::BaseNode::SPtr> childs = core::Context::getRootContext()->getGroupedNodes(g->getId());

        for (auto it=childs.cbegin();it!=childs.cend();it++) {
            if (match_filter(*it,filter)) return true;
        }

    }

    auto match = to_lower(node->getName()).find(filter) != std::string::npos ||
                 to_lower(node->getClassName()).find(filter) != std::string::npos ||
                 std::to_string(node->getId()).find(filter) != std::string::npos;
    return match;
}

void NavigationMenu::showNode(NodeView * view, core::BaseNode::SPtr node, const std::string & filter, bool & fit_to_new_selection) {
    if (! match_filter(node,filter)) return;

    BaseNodeGui::SPtr gui = node->internalData().get<BaseNodeGui>();
    if (!gui) return;
    if (! gui->isInContext(view->getContextId())) return;

    bool selected = ed::IsNodeSelected(gui->getId());
    if (ImGui::Selectable(node->getName().c_str(), selected)) {
        if (!selected) fit_to_new_selection = true;
        ed::SelectNode(gui->getId());
    }
}

void NavigationMenu::showGroup(NodeView * view, core::GroupNode::SPtr node, const std::string & filter, bool & fit_to_new_selection) {
    if (! match_filter(node,filter)) return;

    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());
    BaseNodeGui::SPtr gui = node->internalData().get<BaseNodeGui>();
    if (gui) {
        if (! gui->isInContext(view->getContextId())) return;

        bool selected = ed::IsNodeSelected(gui->getId());
        ImGui::PushID(node.get());
        if (ImGui::TreeNodeEx("##grouptree",ImGuiTreeNodeFlags_OpenOnArrow)) {
            ImGui::SameLine();
            if (ImGui::Selectable(node->getName().c_str(), selected)) {
                if (!selected) fit_to_new_selection = true;
                ed::SelectNode(gui->getId());
            }

            for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {

                if (auto g = std::dynamic_pointer_cast<core::GroupNode>(*it)) showGroup(view,g,filter,fit_to_new_selection);
                else showNode(view,*it,filter,fit_to_new_selection);
            }

            ImGui::TreePop();
        } else {
            ImGui::SameLine();
            if (ImGui::Selectable(node->getName().c_str(), selected)) {
                if (!selected) fit_to_new_selection = true;
                ed::SelectNode(gui->getId());
            }
        }
        ImGui::PopID();
    }
}

void NavigationMenu::draw() {
        ImGui::Checkbox("Save view",&getView()->get_save_view());ImGui::SameLine();
        ImGui::Checkbox("Show Flow",&getView()->get_show_flow());
        ImGui::Checkbox("Show Signals",&getView()->get_show_signals());ImGui::SameLine();
        ImGui::Checkbox("Show Data",&getView()->get_show_data_links());
        ImGui::Checkbox("Show Tasks",&getView()->get_show_tasks());ImGui::SameLine();
        ImGui::Checkbox("Show Widget",&getView()->get_show_widget());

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

//    ImGui::Spacing(); ImGui::SameLine();
//    if (ImGui::TreeNode("Nodes")) {
        bool fit_to_new_selection = false;
        core::Context * root = core::Context::getRootContext();


        for (auto it = root->getGroups().cbegin(); it != root->getGroups().cend(); ++it) {
            if ((*it)->getGroupId()) continue;
            showGroup(getView(),*it,filter,fit_to_new_selection);
        }

        if (ImGui::TreeNode("Data")) {
            for (auto it = root->getDatas().cbegin(); it != root->getDatas().cend(); ++it) {
                if ((*it)->getGroupId()) continue;
                showNode(getView(),*it,filter,fit_to_new_selection);
            }
            ImGui::TreePop();
        }

        if (ImGui::TreeNode("Tasks")) {
            for (auto it = root->getTasks().cbegin(); it != root->getTasks().cend(); ++it) {
                if ((*it)->getGroupId()) continue;
                showNode(getView(),*it,filter,fit_to_new_selection);
            }
            ImGui::TreePop();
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
