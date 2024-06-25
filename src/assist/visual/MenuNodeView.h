#pragma once

#include <string>
#include <vector>
#include <map>
#include <assist/visual/SelectionInsight.h>
#include <assist/visual/NodeLayout.h>
#include <assist/visual/NodeInsight.h>
#include <assist/visual/StyleEditor.h>
#include <assist/visual/ContextSelection.h>
#include <assist/visual/ParamEditor.h>

namespace assist::visual {

class NodeView;
class MainWindow;

class MenuNodeView {
public:

    MenuNodeView();

    void draw(visual::MainWindow * mw,NodeView * view);

    void showContextTabs(NodeView * v);

    void showNodeLayout(NodeView * v);

    void showNodeInsight(NodeView * v);

private:
    bool m_save_view;
    float m_menuWidth, m_rightPaneWidth;

    SelectionInsight m_selectionPane;
    ContextSelection m_contextSelection;
    NodeLayout m_nodeLayout;
    StyleEditor m_styleEditor;
    NodeInsight m_node_insight;
    ParamEditor m_param_editor;

    bool m_showStyleEditor;
    bool m_showGraphEdit;
    bool m_showContextSelection;
    bool m_showParamEditor;

    void ShowMenu(visual::MainWindow * mw,NodeView * view);

};

}
