#pragma once

#include <node-editor.h>
#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/BlockPositionFactory.h>
#include <assist/visual/AutoLayout.h>

namespace assist::visual {

class BlockNodeGui : public ContextNodeGui {
public:

    typedef std::shared_ptr<BlockNodeGui> SPtr;

    BlockNodeGui(core::BlockNode * node)
    : ContextNodeGui(node)
    , m_block(node) {
        AutoLayout::update_layout(node);
        visual::BlockPositionFactory::invoke(m_block);
    }

    virtual ~BlockNodeGui() { }

    Vec4f getColor(NodeView * fw) override;

    void menuAction(NodeView * fw) override;

    void drawTreeMenu(NodeView * fw) override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * /*fw*/) override { return NULL; }

    ContextNodeGui * can_group(ax::NodeEditor::NodeId, ImVec2,  NodeView *) override { return nullptr; }

private:
    core::BlockNode * m_block;

};

}

