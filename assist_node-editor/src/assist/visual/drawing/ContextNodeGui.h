#pragma once

#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/BaseNodeViewer.h>

namespace assist::visual {

class ContextNodeGui : public BaseNodeGui, public virtual ExpandableNodeGui {
    friend struct FrameNode;
public:

    ContextNodeGui(core::BaseNodeContext * node);

    void buildFrame(FrameNode& frame) const override;
    // A folded preview needs only its public proxy pins. Avoid rebuilding the
    // complete hidden subtree every ImGui frame; an opened editor context still
    // materializes its children through EditorFrameGraph::forceChildren.
    bool frameChildrenVisible() const override {
        return getLayout() != FrameNodeLayout::NoLayout && isExpanded();
    }
    std::vector<core::BaseNode*> frameChildren() const override {
        std::vector<core::BaseNode*> children;
        for (auto* child : m_node->getNodes())
            children.push_back(child);
        return children;
    }
    std::size_t framePinCount() const override {
        return frameRangeSize(m_node->getConnectable()) + frameRangeSize(m_node->inputProxies())
            + frameRangeSize(m_node->inputMultiplex()) + frameRangeSize(m_node->outputProxies())
            + frameRangeSize(m_node->outputMultiplex());
    }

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

        if (!p_visible.getValue()) return nullptr;

        // Match the visible group rectangle. A collapsed context has an
        // intrinsic backend size, not its saved expanded p_size. Expanded
        // ChildCanvas groups instead have a header-only backend hit box;
        // their full visual extent is stored in p_size.
        const ImVec2 rendered = ed::GetNodeSize(getId());
        const Vec2d& saved = p_size.getValue();
        ImVec2 targetSize = rendered;
        // The native hit box of a preview tree only covers its title row,
        // while p_size covers the visible tree body. Use the *resolved* layout:
        // projections may differ from the persistent GUI layout.
        const FrameNode* resolved = NodeEditor::findResolvedNode(m_node);
        const bool fullGroupBounds = resolved
            ? (resolved->contextCanvas && resolved->expanded) ||
              resolved->layout == FrameNodeLayout::TreeRoot ||
              resolved->layout == FrameNodeLayout::TreeBranch
            : (getLayout() == FrameNodeLayout::ChildCanvas && isExpanded());
        if (fullGroupBounds) {
            targetSize.x = std::max(targetSize.x, static_cast<float>(saved[0]));
            targetSize.y = std::max(targetSize.y, static_cast<float>(saved[1]));
        }
        if (!(targetSize.x > 0.0f)) targetSize.x = static_cast<float>(m_header_size[0]);
        if (!(targetSize.y > 0.0f)) targetSize.y = static_cast<float>(m_header_size[1]);
        if (!(targetSize.x > 0.0f && targetSize.y > 0.0f)) return nullptr;

        const Vec2d absolute = get_absolute_position();
        const ImVec2 origin(static_cast<float>(absolute[0]), static_cast<float>(absolute[1]));
        if (pos.x < origin.x || pos.x > origin.x + targetSize.x ||
            pos.y < origin.y || pos.y > origin.y + targetSize.y)
            return nullptr;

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

    void doubleClickAction(BaseNodeViewer* fw) override {
        m_was_double_clicked = true;
        ed::DeselectNode(m_ID);
        // Open the ordinary child graph, without changing Tree View defaults.
        if (fw) fw->setContext(m_node);
    }

    std::pair<Vec2d, Vec2d> compute_child_bounding_box();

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
    // Unlike p_size, this is changed only by an explicit resize. Keeping the
    // two separate lets automatic child fitting shrink after a move or fold.
    Params<Vec2d> p_minimum_size;
};

} // namespace assist::visual
