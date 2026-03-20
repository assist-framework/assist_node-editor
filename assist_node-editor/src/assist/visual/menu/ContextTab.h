#pragma once

#include <string>
#include <vector>
#include <map>

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/MenuNodeView.h>

#include <assist/visual/drawing/ContextNodeGui.h>

namespace assist::visual::menu {

class ContextTab : public BaseMenuNodeEditor {
public:

    ContextTab();

    void draw(NodeView * ) override;

    const char * name() const override { return "Context"; }

    void preDraw(NodeView * ) override;

    void postDraw(NodeView * ) override;

private:
    core::ContainerContext* m_current_context;

    char m_buffer[256];
    bool m_edited;
    bool m_context_changed;
};

}
