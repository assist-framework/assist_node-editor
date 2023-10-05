#pragma once

#include <assist/core/model/TaskNode.h>
#include <functional>

namespace assist::visual {

class NodeView;

class NodePopup {
public:

    NodePopup(NodeView *);

    void draw(NodeView *);

    void showPopup();

    void mouseDoubleClick();

    void showTaskInsights();

    void showPinInsights();

private:
    std::map<void* ,std::function<void()> > m_popup;
    std::chrono::system_clock::time_point m_beginPinHoover;
    std::chrono::system_clock::time_point m_beginNodeHoover;
};

}
