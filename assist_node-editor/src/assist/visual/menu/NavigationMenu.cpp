#include <assist/visual/menu/NavigationMenu.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/AutoLayout.h>

namespace assist::visual::menu {

NavigationMenu::NavigationMenu() {
    memset(m_filter,0,256);
}

bool NavigationMenu::match_filter(BaseNodeGui * node, const std::string & filter) {
    if (filter.empty()) return true;


//    if (auto g = std::dynamic_pointer_cast<core::GroupNode>(node)) {
//        std::set<BaseNodeGui::SPtr> & childs = g->getGroupedNodes(g->getId());

//        for (auto it=childs.cbegin();it!=childs.cend();it++) {
//            if (match_filter(*it,filter)) return true;
//        }

//    }

    auto match = to_lower(node->getName()).find(filter) != std::string::npos ||
                 to_lower(node->getClassName()).find(filter) != std::string::npos;
//    || std::to_string(node->getId()).find(filter) != std::string::npos;

    return match;
}

void NavigationMenu::draw(NodeView * view) {
        ImGui::Checkbox("Save view",&view->get_save_view());ImGui::SameLine();
        ImGui::Checkbox("Show Flow",&view->get_show_flow());
        ImGui::Checkbox("Show Signals",&view->get_show_signals());ImGui::SameLine();
        ImGui::Checkbox("Show Data",&view->get_show_data_links());
        ImGui::Checkbox("Show Tasks",&view->get_show_tasks());ImGui::SameLine();
        ImGui::Checkbox("Show Widget",&view->get_show_widget());

        if(ImGui::Button("Fit View")) {
            ed::NavigateToContent();
        }

        ImGui::SameLine();
        if(ImGui::Button("Fit selection")) {
    //            m_reset_view_later = 1;
            ed::NavigateToSelection(true);
        }

        auto* ctx = view->getContext();
        if (ImGui::Button("Auto Layout")) {
            AutoLayout::update_layout(ctx);
        }

        // ImGui::Separator();
        // ImGui::Text("Layout Parameters");

        // ImGui::SliderFloat("Layer spacing", &layerSpacing, 200.0f, 2000.0f);
        // ImGui::SliderFloat("Node spacing",  &nodeSpacing, 10.0f, 200.0f);
        // ImGui::SliderInt("Iterations", &iterations, 1, 20);

        auto rect = view->getClipRect();

        ImGui::Text("Location : %f %f %f %f",rect.Min.x
                                            ,rect.Min.y
                                            ,rect.Max.x
                                            ,rect.Max.y);

        ImGui::Separator();
//        ImGui::Separator();


    ImGui::InputText("Filter", m_filter, 256);
    auto filter = to_lower(m_filter);

    if (filter.size()) ImGui::SetNextItemOpen(true);

    bool fit_to_new_selection = false;

    // for (auto it = NodeEditor::getContext()->getGroups().cbegin(); it != NodeEditor::getContext()->getGroups().cend(); ++it) {
    //     if (! match_filter((*it).get(),filter)) continue;
    //     if (! (*it)->isInContext(view->getContextId())) continue;

    //     if (ImGui::Selectable((*it)->getName())) {
    //         ed::SelectNode((*it)->getId());
    //         ed::NavigateToSelection();
    //     }
    // }

    for (auto n : core::Context::getRootContext()->getNodes()) {
        auto node = NodeEditor::toGui(n);
        if (! match_filter(node,filter)) continue;
        // if (! node->isInContext(view->getContextId())) continue;

        if (ImGui::Selectable(node->getName())) {
            ed::SelectNode(node->getId());
            ed::NavigateToSelection();
        }
    }

    if (fit_to_new_selection) {
        ed::NavigateToSelection();
    }
}

//Force id to 1 to show in second
int navigation_menu = MenuNodeView::addMenu<NavigationMenu>(1);

}
