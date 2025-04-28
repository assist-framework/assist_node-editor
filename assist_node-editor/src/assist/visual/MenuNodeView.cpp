#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/MenuNodeView.h>
#include <assist/visual/NodeView.h>

namespace assist::visual {

static std::map<size_t,std::function<BaseMenuNodeEditor::SPtr()> > s_menu_creator;

int MenuNodeView::addMenu(size_t id, std::function<BaseMenuNodeEditor::SPtr()> f) {
    s_menu_creator[id] = f;
    return s_menu_creator.size();
}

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

void MenuNodeView::update() {
    //sync menu with factory
    for (auto it=s_menu_creator.cbegin();it!=s_menu_creator.cend();it++) {
        auto menu = m_menu.find(it->first);
        if (menu == m_menu.cend()) {
            auto menu = it->second();
            menu->m_menu = this;
            //initFromXml(menu.get());
            m_menu[it->first] = menu;
        }
    }
}

void MenuNodeView::showMenu(NodeView * v) {
    ImGui::BeginTabBar("NodeviewMenuBar",ImGuiTabBarFlags_Reorderable);    

    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        if (ImGui::BeginTabItem(it->second->name())) {
            it->second->draw(v);
            ImGui::EndTabItem();
        }
    }

    ImGui::EndTabBar();
}



}
