#pragma once

#include <assist/core/model/TaskNode.h>
#include <functional>
#include <assist/visual/utils/MenuNodeFactory.h>

namespace assist::visual {

class NodeView;

class MenuNodePopup : public MenuSelectionDrawer {
public:
    typedef std::shared_ptr<MenuNodePopup> SPtr;

    MenuNodePopup(core::BaseNode::WPtr n)
    : m_node(n) {}

    void draw();

    core::BaseNode::WPtr getNode() { return m_node; }

private:
    core::BaseNode::WPtr  m_node;
};

class NodePopup {
public:

    NodePopup(NodeView *);

    void draw(NodeView *);

    void showPopup();

    void mouseDoubleClick();

    void showTaskInsights();

    void showPinInsights();

private:
    std::vector<MenuNodePopup::SPtr> m_popup;

    std::chrono::system_clock::time_point m_beginPinHoover;
    std::chrono::system_clock::time_point m_beginNodeHoover;
};

}
