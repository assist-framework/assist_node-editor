#pragma once

#include <string>
#include <vector>
#include <map>

#include <assist/core/model/TaskNode.h>

namespace assist::visual {

class NodeView;

class ContextSelection {
public:

    ContextSelection(NodeView *);

    void draw(NodeView *);

    unsigned getCid() { return m_context_id; }

    void setCid(unsigned cid) { m_context_id = cid; }

    void showTabs();

private:
    unsigned m_context_id;
    int m_select_context_id;
    bool m_showContextSelection;
};

}
