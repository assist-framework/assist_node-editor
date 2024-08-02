#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/MenuNodeView.h>
#include <assist/visual/NodeView.h>

namespace assist::visual {

static std::map<size_t,std::function<BaseMenuNodeEditor::SPtr()> > s_menu_creator;

NodeView * BaseMenuNodeEditor::getView() { return m_menu->getView(); }

int MenuNodeView::addMenu(size_t id, std::function<BaseMenuNodeEditor::SPtr()> f) {
    s_menu_creator[id] = f;
    return s_menu_creator.size();
}

MenuNodeView::MenuNodeView(NodeView * owner)
: m_owner(owner)
, m_leftPaneWidth(200)
, m_shareLoad(NULL)
{}

void MenuNodeView::preDraw() {
//    m_contextSelection.showTabs(v);
    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        it->second->preDraw();
    }
}

void MenuNodeView::drawInNodeED() {
//    if (m_showGraphEdit)
//        m_nodeLayout.node_draw(v);
    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        it->second->drawInNodeED();
    }
}

void MenuNodeView::postDraw() {
//    m_node_insight.draw(v);
//    m_contextSelection.postDrawContextSelection(v);
    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        it->second->postDraw();
    }

}

void MenuNodeView::draw_menu() {
    if (m_leftPaneWidth<MINIMUM_SPLITTER_WIDTH) return;

    //sync menu with factory
    for (auto it=s_menu_creator.cbegin();it!=s_menu_creator.cend();it++) {
        auto menu = m_menu.find(it->first);
        if (menu == m_menu.cend()) {
            auto menu = it->second();
            menu->m_menu = this;
            initFromXml(menu.get());
            m_menu[it->first] = menu;
        }
    }


    m_rightPaneWidth = ImGui::GetWindowWidth()-100-m_leftPaneWidth;
    Splitter("##Splitter", true, 4.0f, &m_leftPaneWidth, &m_rightPaneWidth, MINIMUM_SPLITTER_WIDTH, MINIMUM_SPLITTER_WIDTH);

    ImGui::BeginChild("MenuNodeViewSelection", ImVec2(m_leftPaneWidth, 0), false);
    ShowMenu();
    ImGui::EndChild();

    ImGui::SameLine();
}

void MenuNodeView::ShowMenu() {
    ImGui::BeginTabBar("NodeviewMenuBar",ImGuiTabBarFlags_Reorderable);    

    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        if (ImGui::BeginTabItem(it->second->name())) {
            it->second->draw();
            ImGui::EndTabItem();
        }
    }

    ImGui::EndTabBar();
}



}
