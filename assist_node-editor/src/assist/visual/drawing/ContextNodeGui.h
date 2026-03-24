#pragma once

#include <assist/visual/drawing/GeneralNodeGui.h>

namespace assist::visual {

class ContextNodeGui
    : public GeneralNodeGui
    , public ExpandableNodeGui
{
    bool m_was_double_clicked;

public:
    ContextNodeGui(core::BaseNodeContext * node);

    void draw(NodeView* fw) override;
    void draw_nodes(NodeView * fw, Vec2d offset = {0, 0});
    inline float drawHeader(float size) override { return doDrawHeader(size, getName()); }
    
    void renderWidget(int tabs_y, NodeView * fw) override {
        if (!isExpanded()) return;
        for (auto node : getNodeContext()->getNodes()) {
            auto gui = NodeEditor::toGui(node);
            gui->renderWidget(tabs_y,fw);
        }
}

    void fit_size_to_childs(NodeView * fw);
    void resizeAction(NodeView * fw) override;

    virtual ContextNodeGui * can_group(ax::NodeEditor::NodeId id,  NodeView * fw) = 0;

    inline core::BaseNodeContext * getNodeContext() const { return dynamic_cast<core::BaseNodeContext*>(m_node); }
    
    inline bool was_double_clicked() { return m_was_double_clicked; }

    void doubleClickAction(NodeView * /*fw*/) override { 
        m_was_double_clicked = true; 
        ed::DeselectNode(m_ID); 
    };

    void draw_input_fake_nodes(NodeView* fw, Vec2d pos);
    void draw_output_fake_nodes(NodeView* fw, Vec2d pos);

    std::pair<Vec2d, Vec2d> compute_child_bounding_box();
private:
    float draw_external_pins(NodeView * fw);
    void drawExportedFakeNodes(NodeView* fw);
    
};

} // namespace assist::visual