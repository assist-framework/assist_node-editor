#pragma once
#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <assist/core/model/Base.h>
#include <assist/core/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/visual/widget/WidgetFactory.h>
#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/visual/custom_gui/CustomGUI/Utils.h>
#include <assist/core/visual/node-editor.h>
#include <assist/core/visual/drawing/BaseNodeGui.h>
#include <assist/core/visual/drawing/NodeTaskGui.h>
#include <assist/core/visual/drawing/DataNodeGui.h>
#include <assist/core/visual/MenuNodeFactory.h>

namespace assist::visual {

class NodeView;

class SelectionInsight : public MenuSelectionDrawer {
public:

    SelectionInsight(NodeView *);

    void draw(NodeView *);

    void showSelection();

    void showWidget();

private:
    float m_height_selection,m_bottom_height_selection;
//    core::BaseNode::WPtr m_widget_node;
//    BaseWidgetSplitDrawer::SPtr m_widget_draw;


};

}
