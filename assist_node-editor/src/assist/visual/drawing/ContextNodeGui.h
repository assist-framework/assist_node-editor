#pragma once

#include <assist/visual/drawing/GeneralNodeGui.h>

namespace assist::visual {

class ContextNodeGui : public BaseNodeGui, public virtual ExpandableNodeGui {
    friend struct FrameNode;
public:

    Params<unsigned> p_layout_policy;

    ContextNodeGui(core::BaseNodeContext * node);

    void buildFrame(FrameNode& frame) const override;
    bool frameChildrenVisible() const override { return getLayout() != FrameNodeLayout::NoLayout; }
    std::vector<core::BaseNode*> frameChildren() const override {
        auto nodes = m_node->getNodes();
        return {nodes.begin(), nodes.end()};
    }
    std::size_t framePinCount() const override {
        return frameRangeSize(m_node->getConnectable()) + frameRangeSize(m_node->inputProxies())
            + frameRangeSize(m_node->inputMultiplex()) + frameRangeSize(m_node->outputProxies())
            + frameRangeSize(m_node->outputMultiplex());
    }

    FrameLayoutPolicy getLayoutPolicy() const;
    void setLayoutPolicy(FrameLayoutPolicy policy);

    virtual Vec4f getColor(BaseNodeViewer * fw) = 0;

    void fit_size_to_childs(BaseNodeViewer * fw);

    void resizeAction(BaseNodeViewer * fw) override;

    void get_links(std::unordered_set<LinkGui*> & links) override;

    Iterable<BaseSocket> input_sockets() override;

    Iterable<BaseSocket> output_sockets() override;

    Iterable<BaseSocket> all_input_sockets();

    Iterable<BaseSocket> all_output_sockets();

    // provide a default behavior, override this function to disable the grouping capabilities or specifying filter.
    virtual ContextNodeGui * can_group(ax::NodeEditor::NodeId id, ImVec2 pos,  NodeView * fw) {
        if (getId() == id) return NULL;

        Vec2d const& size = p_size.getValue();

        auto ap = get_absolute_position();
        auto g_pos = ImVec2(ap[0], ap[1]);
        auto g_sz = ImVec2(size[0],size[1]);

        if (pos[0]<g_pos.x) return NULL;
        if (pos[0]>g_pos.x+g_sz.x) return NULL;
        if (pos[1]<g_pos.y) return NULL;
        if (pos[1]>g_pos.y+g_sz.y) return NULL;

        if (FrameNode* frameNode = NodeEditor::findResolvedNode(m_node)) {
            for (FrameNode* child : frameNode->children) {
                if (auto* group = dynamic_cast<ContextNodeGui*>(child->gui)) {
                    if (auto* result = group->can_group(id, pos, fw)) return result;
                }
            }
        } else {
            for (auto n : getNodeContext()->getNodes()) {
                auto gui = NodeEditor::toGui(n);
                if (ContextNodeGui* g = dynamic_cast<ContextNodeGui*>(gui)) {
                    auto res = g->can_group(id, pos, fw);
                    if (res) return res;
                }
            }
        }

        return this;
    }

    inline core::BaseNodeContext * getNodeContext() const { return m_node; }
    
    inline bool was_double_clicked() { return m_was_double_clicked; }

    void doubleClickAction(BaseNodeViewer * /*fw*/) override {
        m_was_double_clicked = true; 
        ed::DeselectNode(m_ID); 
    }

    std::pair<Vec2d, Vec2d> compute_child_bounding_box();

protected:
    void onLayoutChanged(FrameNodeLayout ) override {
//        if (layout != FrameNodeLayout::NoLayout) expand();
    }

public:

    ed::NodeId getId() const override { return m_ID; }

    const std::type_info & getOwnerType() override { return typeid(*m_node); }

    const char * getName() const override { return m_node->getName(); }

    core::ContainerContext * getContext() const override { return m_node->getParent(); }


private:

    
    void doResizeAction(BaseNodeViewer *fw, Vec2d min_box, Vec2d max_box);
    std::vector<BaseNodeGui*> resolvedChildren() const;

private:
    ed::NodeId m_ID;
    bool m_was_double_clicked;
    core::BaseNodeContext * m_node;
    ResizeAreaGui m_resize;
};

} // namespace assist::visual
