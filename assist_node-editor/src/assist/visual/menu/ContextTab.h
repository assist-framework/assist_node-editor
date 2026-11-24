#pragma once

#include <assist/core/model/Base.h>
#include <vector>
#include <memory>

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/MenuNodeView.h>

#include <assist/visual/drawing/ContextNodeGui.h>

namespace assist::visual::menu {

class ContextTab : public BaseMenuNodeEditor {
public:

    ContextTab();

    void draw(BaseNodeViewer * ) override;

    const char * name() const override { return "Context"; }

    void preDraw(BaseNodeViewer * ) override;

    void postDraw(BaseNodeViewer * ) override;

private:
    struct Tab {
        core::ContainerContext* context = nullptr;
        BaseNodeGui* frame = nullptr;
        std::weak_ptr<void> lifetime;
    };
    std::vector<Tab> m_open_tab;

    void try_open(core::ContainerContext* context, BaseNodeGui* frame = nullptr);
    static bool contextAlive(core::ContainerContext* context, core::ContainerContext* root);
    static void navigate(BaseNodeViewer* view, const Tab& tab);
    void draw_children_menu(BaseNodeViewer * view, std::vector<core::ContainerContext*> const& children);
};

}
