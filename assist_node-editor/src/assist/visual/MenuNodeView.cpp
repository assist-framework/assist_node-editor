#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/MenuNodeView.h>
#include <assist/visual/NodeView.h>

namespace assist::visual {

static std::map<size_t,std::function<BaseMenuNodeEditor::SPtr()> > s_menu_creator;

int MenuNodeView::addMenu(size_t id, std::function<BaseMenuNodeEditor::SPtr()> f) {
    s_menu_creator[id] = f;
    return s_menu_creator.size();
}

MenuNodeView::MenuNodeView()
: m_menuWidth(200.0)
{}

void MenuNodeView::preDraw(NodeView * v) {
//    m_contextSelection.showTabs(v);
    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        it->second->preDraw(v);
    }
}

void MenuNodeView::drawInNodeED(NodeView * v) {
//    if (m_showGraphEdit)
//        m_nodeLayout.node_draw(v);
    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        it->second->drawInNodeED(v);
    }
}

void MenuNodeView::postDraw(NodeView * v) {
//    m_node_insight.draw(v);
//    m_contextSelection.postDrawContextSelection(v);
    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        it->second->postDraw(v);
    }

}

void MenuNodeView::draw_menu(NodeView * view) {
    //sync menu with factory
    for (auto it=s_menu_creator.cbegin();it!=s_menu_creator.cend();it++) {
        auto menu = m_menu.find(it->first);
        if (menu == m_menu.cend()) m_menu[it->first] = it->second();
    }


    m_rightPaneWidth = ImGui::GetWindowWidth()-100-m_menuWidth;
    Splitter("##Splitter", true, 4.0f, &m_menuWidth, &m_rightPaneWidth, MINIMUM_SPLITTER_WIDTH, MINIMUM_SPLITTER_WIDTH);

    ImGui::BeginChild("Selection", ImVec2(m_menuWidth, 0), false);
    if (m_menuWidth>MINIMUM_SPLITTER_WIDTH) ShowMenu(view);

    ImGui::EndChild();

    ImGui::SameLine();
}

void MenuNodeView::ShowMenu(NodeView * view) {
//    if(ImGui::Button("Hide")) {
//        m_menuWidth = MINIMUM_SPLITTER_WIDTH;
//    }

//    ImGui::SameLine();
    ImGui::BeginTabBar("NodeviewMenuBar",ImGuiTabBarFlags_Reorderable);    
        for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
            if (ImGui::BeginTabItem(it->second->name())) {
                it->second->draw(view);
                ImGui::EndTabItem();
            }
        }

//        if (ImGui::BeginTabItem("Selection")) {
//            m_selectionPane.showSelection(view);
//            ImGui::EndTabItem();
//        }

//        if (ImGui::BeginTabItem("Navigation")) {

//            m_selectionPane.showNavigation(view);

//            ImGui::EndTabItem();
//        }

//        if (ImGui::BeginTabItem("Style")) {
//            m_styleEditor.draw(view);
//            ImGui::EndTabItem();
//        }

//        if (ImGui::BeginTabItem("Tags")) {
//            m_param_editor.draw(view);
//            ImGui::EndTabItem();
//        }

//        if (ImGui::BeginTabItem("Layout")) {
//            m_nodeLayout.draw(view);
//            ImGui::EndTabItem();
//        }

    ImGui::EndTabBar();
}



}
