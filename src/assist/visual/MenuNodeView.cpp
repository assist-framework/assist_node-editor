#include <assist/visual/SelectionInsight.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/MenuNodeView.h>
#include <assist/visual/NodeView.h>

namespace assist::visual {

MenuNodeView::MenuNodeView()
: m_menuWidth(200.0)
, m_showStyleEditor(false)
, m_showGraphEdit(false)
, m_showContextSelection(false)
, m_showParamEditor(false)
{}

void MenuNodeView::showContextTabs(NodeView * v) {
    m_contextSelection.showTabs(v);
}

void MenuNodeView::showNodeLayout(NodeView * v) {
    if (m_showGraphEdit)
        m_nodeLayout.node_draw(v);
}

void MenuNodeView::showNodeInsight(NodeView * v) {
    m_node_insight.draw(v);
    m_contextSelection.postDrawContextSelection(v);
}

void MenuNodeView::draw(visual::MainWindow * mw,NodeView * view) {
    m_rightPaneWidth = ImGui::GetWindowWidth()-100-m_menuWidth;
    Splitter("##Splitter", true, 4.0f, &m_menuWidth, &m_rightPaneWidth, MINIMUM_SPLITTER_WIDTH, MINIMUM_SPLITTER_WIDTH);

    ImGui::BeginChild("Selection", ImVec2(m_menuWidth, 0), false);
    if (m_menuWidth>MINIMUM_SPLITTER_WIDTH) ShowMenu(mw,view);

    ImGui::EndChild();

    ImGui::SameLine();
}
#if 0
void MenuNodeView::ShowMenu(visual::MainWindow * mw,NodeView * view) {
    if(ImGui::Button("Hide")) {
        m_menuWidth = MINIMUM_SPLITTER_WIDTH;
    }

    ImGui::SameLine();
    ImGui::Checkbox("Save view",&m_save_view);

    if(ImGui::Button("Edit Style")) {
        m_showStyleEditor = true;
    }
    ImGui::SameLine();
    if(ImGui::Button("Graph Layout")) {
        m_showGraphEdit = true;
        m_nodeLayout.m_recompute_center = true;
    }
    if(ImGui::Button("Context")) {
        m_showContextSelection = true;
    }
    ImGui::SameLine();
    if(ImGui::Button("Tags")) {
        m_showParamEditor = true;
//        m_select_context_id = m_context_id;
    }

    if (m_showStyleEditor) {
        if (!ImGui::Begin("Style", &m_showStyleEditor)) {
            ImGui::End();
        } else {
            m_styleEditor.draw(view);
            ImGui::End();
        }
    }

    if (m_showGraphEdit) {
        if (!ImGui::Begin("GraphEdit", &m_showGraphEdit)) {
            ImGui::End();
        } else {
            m_nodeLayout.draw(view);
            ImGui::End();
        }
    }

    if (m_showContextSelection) {
        if (!ImGui::Begin("Context", &m_showContextSelection)) {
            ImGui::End();
        } else {
            m_contextSelection.draw(view);
            ImGui::End();
        }
    }

    if (m_showParamEditor) {
        if (!ImGui::Begin("Param Editor", &m_showParamEditor)) {
            ImGui::End();
        } else {
            m_param_editor.draw(view);
            ImGui::End();
        }
    }


    if(ImGui::Button("Fit View")) {
        ed::NavigateToContent();
    }

    ImGui::SameLine();
    if(ImGui::Button("Fit selection")) {
//            m_reset_view_later = 1;
        ed::NavigateToSelection(true);
    }

    ImGui::Checkbox("Show Signals",&view->m_show_signals);
    ImGui::Checkbox("Show Data",&view->m_show_data_links);
    ImGui::Checkbox("Show Tasks",&view->m_show_tasks);

    m_selectionPane.draw(mw,view);
}

#else
void MenuNodeView::ShowMenu(visual::MainWindow * /*mw*/,NodeView * view) {
//    if(ImGui::Button("Hide")) {
//        m_menuWidth = MINIMUM_SPLITTER_WIDTH;
//    }

//    ImGui::SameLine();
    ImGui::BeginTabBar("NodeviewMenuBar",ImGuiTabBarFlags_Reorderable);
        if (ImGui::BeginTabItem("Selection")) {
            m_selectionPane.showSelection(view);
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Navigation")) {
            ImGui::Checkbox("Save view",&m_save_view);
            ImGui::Checkbox("Show Signals",&view->m_show_signals);
            ImGui::Checkbox("Show Data",&view->m_show_data_links);
            ImGui::Checkbox("Show Tasks",&view->m_show_tasks);

            if(ImGui::Button("Fit View")) {
                ed::NavigateToContent();
            }

            ImGui::SameLine();
            if(ImGui::Button("Fit selection")) {
        //            m_reset_view_later = 1;
                ed::NavigateToSelection(true);
            }

            ImGui::Separator();
            m_selectionPane.showNavigation(view);

            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Style")) {
            m_styleEditor.draw(view);
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Tags")) {
            m_param_editor.draw(view);
            ImGui::EndTabItem();
        }

//        if (ImGui::BeginTabItem("Layout")) {
//            m_nodeLayout.draw(view);
//            ImGui::EndTabItem();
//        }

    ImGui::EndTabBar();



//    if(ImGui::Button("Edit Style")) {
//        m_showStyleEditor = true;
//    }
//    ImGui::SameLine();
//    if(ImGui::Button("Graph Layout")) {
//        m_showGraphEdit = true;
//        m_nodeLayout.m_recompute_center = true;
//    }
//    if(ImGui::Button("Context")) {
//        m_showContextSelection = true;
//    }
//    ImGui::SameLine();
//    if(ImGui::Button("Tags")) {
//        m_showParamEditor = true;
////        m_select_context_id = m_context_id;
//    }

//    if (m_showStyleEditor) {
//        if (!ImGui::Begin("Style", &m_showStyleEditor)) {
//            ImGui::End();
//        } else {
//            m_styleEditor.draw(view);
//            ImGui::End();
//        }
//    }

//    if (m_showGraphEdit) {
//        if (!ImGui::Begin("GraphEdit", &m_showGraphEdit)) {
//            ImGui::End();
//        } else {
//            m_nodeLayout.draw(view);
//            ImGui::End();
//        }
//    }

//    if (m_showContextSelection) {
//        if (!ImGui::Begin("Context", &m_showContextSelection)) {
//            ImGui::End();
//        } else {
//            m_contextSelection.draw(view);
//            ImGui::End();
//        }
//    }

//    if (m_showParamEditor) {
//        if (!ImGui::Begin("Param Editor", &m_showParamEditor)) {
//            ImGui::End();
//        } else {
//            m_param_editor.draw(view);
//            ImGui::End();
//        }
//    }





//    m_selectionPane.draw(mw,view);

}
#endif
}
