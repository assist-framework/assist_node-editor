#pragma once

#include <node-editor.h>
#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/NodeGuiFactory.h>

namespace assist::visual {

class BlockNodeGui : public ContextNodeGui {
public:

    typedef std::shared_ptr<BlockNodeGui> SPtr;

    BlockNodeGui(core::BlockNode * node)
    : ContextNodeGui(node)
    , m_block(node) {
        UpdateLayout::initialize_missing_layout(node);
        visual::BlockPositionFactory::invoke(m_block);
    }

    virtual ~BlockNodeGui() { }

    Vec4f getColor(BaseNodeViewer * fw) override;

    void buildFrame(FrameNode& frame) const override;

    virtual void menuAction(BaseNodeViewer * fw) override;

    void drawTreeMenu(BaseNodeViewer * fw) override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(BaseNodeViewer * /*fw*/) override { return NULL; }

    ContextNodeGui * can_group(ax::NodeEditor::NodeId, ImVec2,  NodeView *) override { return nullptr; }

private:
    core::BlockNode * m_block;

};

}
