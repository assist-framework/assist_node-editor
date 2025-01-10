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
#include <assist/visual/MenuNodeView.h>
#include <assist/visual/NodeView.h>

namespace assist::visual::menu {

class NavigationMenu : public BaseMenuNodeEditor {
public:

    NavigationMenu();

    void draw(NodeView * view);

    const char * name() const override { return "Navigation"; }

private:
    char m_filter[256];

    void showNode(NodeView * view, core::BaseNode::SPtr node, const std::string & filter,bool & fit_to_new_selection);
    void showGroup(NodeView * view, core::GroupNode::SPtr node, const std::string & filter,bool & fit_to_new_selection);
    bool match_filter(core::BaseNode::SPtr node, const std::string & filter);
    bool match_filter(core::BaseNode::SPtr node, const std::string & filter,const std::set<core::BaseNode::SPtr> & childs);
};

}
