#pragma once

#include "assist/core/model/Base.h"
#include "assist/visual/NodeView.h"
#include <vector>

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
    std::vector<core::ContainerContext*> m_open_tab;

    void change_context(NodeView * view, core::ContainerContext * new_context);
    bool try_open(core::ContainerContext * context);
};

}
