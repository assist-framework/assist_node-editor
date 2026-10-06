#pragma once

#include <functional>
#include <utility>
#include <node-editor.h>
#include <assist/core/model/Context.h>
#include <assist/core/type/Vec.h>
#include <assist/visual/Utils.h>

namespace assist::visual {

class ContextNodeGui;

class BaseNodeViewer {
public:
    virtual void beginDrawFrame() = 0;
    virtual bool registerNodeId(ed::NodeId id) = 0;
    virtual bool registerPinId(ed::PinId id) = 0;
    virtual bool registerLinkId(ed::LinkId id) = 0;

    virtual void draw_tool_tip(core::Allocator * t, std::function<void()> d, int priority = 0) = 0;

    // Data/connectable tooltips in the Node Editor use the same persistence
    // explanation as tree/menu/OpenGL views. Keeping this overload here avoids
    // duplicating AST save semantics inside the Node Editor renderer.
    void draw_tool_tip(core::BaseConnectable * t, std::function<void()> d, int priority = 0) {
        if (!t || !d) return;
        draw_tool_tip(static_cast<core::Allocator*>(t), [t, draw = std::move(d)]() mutable {
            draw();
            if (auto * data = dynamic_cast<core::BaseData*>(t)) {
                ImGui::SeparatorText("Save status");
                draw_save_status_tooltip_content(data);
            }
        }, priority);
    }

    virtual ContextNodeGui * getGroupingGroup() = 0;

    virtual float & get_resizePadding() = 0;

    virtual Vec4f & get_task_color() = 0;

    virtual Vec4f & get_data_color() = 0;

    virtual Vec4f & get_group_color() = 0;

    virtual Vec4f & get_block_color() = 0;

    virtual bool get_show_external() = 0;

    virtual void set_show_external(bool b) = 0;

    virtual bool get_show_internal_signals() const { return false; }

    virtual core::ContainerContext* getContext() = 0;

    virtual void setContext(core::ContainerContext* context) = 0;
    virtual void revealNode(core::BaseNode* node) = 0;
    virtual void setExpanded(ContextNodeGui* context, bool expanded) = 0;
};

}
