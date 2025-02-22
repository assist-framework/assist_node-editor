#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/ActionMenuNodeFactory.h>

namespace assist::visual {

class NodeView;

class NodeInsight {
public:

    NodeInsight();

    void draw(NodeView *);

private:
    std::chrono::system_clock::time_point m_beginHooverTime;
    void * m_hoover;
};

}
