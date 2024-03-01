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

    const std::string & getCid() { return m_context_id; }

    void setCid(const std::string & cid) {
        m_context_id = cid;
        m_edited = false;
        m_context_changed = true;
    }

    void showTabs();

    bool contextChanged() { return m_context_changed; }

private:
    std::string m_context_id;
//    std::string m_select_context_id;
    bool m_showContextSelection;
    char m_buffer[256];
    bool m_edited;
    bool m_context_changed;
};

}
