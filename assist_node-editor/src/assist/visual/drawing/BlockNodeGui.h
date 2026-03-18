#pragma once

#include <assist/visual/drawing/ResizeAreaGui.h>
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/node-editor.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/BlockPositionFactory.h>

namespace assist::visual {

class BlockNodeGui : public GeneralNodeGui , public ExpandableNodeGui {
public:

    typedef std::shared_ptr<BlockNodeGui> SPtr;

    BlockNodeGui(core::BlockNode * node)
    : GeneralNodeGui(node)
    , m_ID(this)
    , m_node(node)
    {
        visual::BlockPositionFactory::invoke(m_node);
    }

    virtual ~BlockNodeGui() { }

    void draw(NodeView * fw) override;

    Vec4f getColor(NodeView * fw) override;

    float drawHeader(float size) override;

    void get_links(std::vector<LinkGui*> & links) override;

    // void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void show_nodes(NodeView * fw);

    void drawTreeMenu(NodeView * fw) override;

    const char * getName() const override { return m_node->getName(); }

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * /*fw*/) override { return NULL; }

    // inline bool isInContext(const std::string & cid) const {
    //     if (cid.empty()) return true;

    //     auto it=m_params.find(cid);
    //     return it!=m_params.cend();
    // }

    inline ed::NodeId getId() const override{ return m_ID; }

    void draw_resize(NodeView * fw);

    BlockNodeGui * can_group(ax::NodeEditor::NodeId id,  NodeView * fw);

    void fit_size_to_childs(NodeView *fw);

    inline void renderWidget(int tabs_y, NodeView * fw) override {
        const auto & model_grouped_nodes = getChilds();
        for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
            (*it)->renderWidget(tabs_y,fw);
        }
    }

    std::vector<BaseNodeGui *> getChilds();

    Iterable<BaseSocket> input_sockets() override {
        auto res = core::makeMultiIterable<BaseSocket>();

        for(auto input : m_node->inputProxies()) {
            if(auto pin = NodeEditor::toPinGui(input))
                res.add(pin->input_sockets());
        }

        return res;
    }

    Iterable<BaseSocket> output_sockets() override {
        auto res = core::makeMultiIterable<BaseSocket>();

        for(auto output : m_node->outputProxies()) {
            if(auto pin = NodeEditor::toPinGui(output))
                res.add(pin->output_sockets());
        }

        return res;
    }

    const std::type_info & getOwnerType() override { return m_node->getTypeInfo(); }

    core::BaseNode* getNode() const override { return m_node; }

private:
    ed::NodeId m_ID;
    core::BlockNode * m_node;

    void drawExportedFakeNodes(NodeView* fw);

};

}

