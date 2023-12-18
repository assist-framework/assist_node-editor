#pragma once

#include <assist/core/model/TaskNode.h>
#include <functional>
#include <assist/visual/utils/MenuNodeFactory.h>

namespace assist::visual {

class NodeView;

class NodeInsight {
public:

    NodeInsight(NodeView *);

    void draw(NodeView *);

//    void mouseDoubleClick();

    void showTaskInsights();

    void showPinInsights();

private:
    std::chrono::system_clock::time_point m_beginHooverTime;
    void * m_hoover;
};

}
