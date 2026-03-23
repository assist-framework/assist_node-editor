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
    std::vector<core::ContainerContext*> m_open_tab;

    void change_context(NodeView * view, core::ContainerContext * new_context);
    void try_open(core::ContainerContext * context);

    void draw_children_menu(NodeView * view, std::vector<core::ContainerContext*> const& children);
};

}
