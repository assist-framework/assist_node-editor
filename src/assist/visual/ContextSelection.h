#pragma once

#include <string>
#include <vector>
#include <map>

#include <assist/core/model/TaskNode.h>

namespace assist::visual {

class NodeView;

class ContextSelection {
public:

    ContextSelection();

    void draw(NodeView *);

//    const std::string & getCid() const { return m_context_id; }

//    void setCid(const std::string & cid) {
//        m_context_id = cid;
//        m_edited = false;
//        m_context_changed = true;
//    }

    void showTabs(NodeView * );

    void postDrawContextSelection(NodeView * );

private:


    char m_buffer[256];
    bool m_edited;
    bool m_context_changed;
};

}
