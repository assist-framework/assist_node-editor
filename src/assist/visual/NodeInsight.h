#pragma once

#include <assist/core/model/TaskNode.h>
#include <functional>
#include <assist/visual/ActionMenuNodeFactory.h>

namespace assist::visual {

class NodeView;

class NodeInsight {
public:

    NodeInsight(NodeView *);

    void draw(NodeView *);

private:
    std::chrono::system_clock::time_point m_beginHooverTime;
    void * m_hoover;

    void showTaskInsights();

    void showPinInsights();

    void showDataNodeInsights(core::BaseNode * node);

    void showlocalTaskInsights(core::LocalTask * task);

    void showTaskNodeInsights(core::TaskNode * task);
};

}
