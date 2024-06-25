#pragma once
#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <assist/core/model/Base.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/Utils.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/ActionMenuNodeFactory.h>

namespace assist::visual {

class NodeView;

class SelectionInsight {
public:

    SelectionInsight();

    void draw(MainWindow *mw, NodeView *);

    void showSelection(NodeView * view);

    void showNavigation(NodeView * view);

//    void showWidget(visual::MainWindow * mw);

private:
    float m_height_selection,m_bottom_height_selection;
//    BaseWidgetData::SPtr m_widget;
    char m_filter[256];
};

}
