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

    const std::string & getCid() const { return m_context_id; }

    void setCid(const std::string & cid) {
        m_context_id = cid;
        m_edited = false;
        m_context_changed = true;
    }

    void showTabs();

    void postDrawContextSelection();

private:
    std::string m_context_id;
//    std::string m_select_context_id;
    bool m_showContextSelection;
    char m_buffer[256];
    bool m_edited;
    bool m_context_changed;
};

}
