#pragma once

#include <string>
#include <vector>
#include <map>

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/MenuNodeView.h>

namespace assist::visual::menu {

class ContextSelection : public BaseMenuNodeEditor {
public:

    ContextSelection();

    void draw(NodeView * ) override;

//    const std::string & getCid() const { return m_context_id; }

//    void setCid(const std::string & cid) {
//        m_context_id = cid;
//        m_edited = false;
//        m_context_changed = true;
//    }

    const char * name() const override { return "Context"; }

    void preDraw(NodeView * ) override;
//    void showTabs(NodeView * );

    void postDraw(NodeView * ) override;

private:


    char m_buffer[256];
    bool m_edited;
    bool m_context_changed;
};

}
