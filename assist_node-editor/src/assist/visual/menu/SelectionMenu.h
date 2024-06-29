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

class SelectionMenu : public BaseMenuNodeEditor {
public:

    void draw(NodeView *);

    const char * name() const override { return "Selection"; }

private:
    void drawParam(core::BaseParameter::SPtr p);

    template<class T>
    void draw_input(std::shared_ptr<T> link);

    template<class T>
    void draw_output(std::shared_ptr<T> signal);

    template<class T>
    void draw_inoutput(std::shared_ptr<T> link);

    void draw_task(NodeTaskGui * task);

    void draw_data(DataNodeGui * task);

    void draw_group(GroupNodeGui * task);
};

}
