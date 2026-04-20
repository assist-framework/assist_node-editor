#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/ResizeAreaGui.h>
#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

class GeneralNodeGui : public BaseNodeGui {
public:

    typedef std::shared_ptr<GeneralNodeGui> SPtr;
    typedef std::weak_ptr<GeneralNodeGui> WPtr;

    GeneralNodeGui(core::BaseNode* node)
    : m_resize(this)
    , m_node(node) {}

    core::BaseNode * getNode() const { return m_node; }

    float drawHeader(float size) override;

    void drawPins(NodeView * fw);

    void draw(NodeView * fw) override;

    void get_links(std::unordered_set<LinkGui*> & links) override;

    void resizeAction(NodeView * fw) override;

    void doResizeAction(NodeView * fw, Vec2d min_box, Vec2d max_box);

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void drawTreeMenu(NodeView * fw) override;

    const char * getName() const override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * fw) override;

    void renderWidget(int , NodeView * ) override;

    Iterable<BaseSocket> input_sockets() override {
        auto res = core::makeMultiIterable<BaseSocket>();

        for (auto c : getNode()->getConnectable()) {
            auto pin = NodeEditor::toPinGui<DataNodePin>(c);
            if(pin) res.add(pin->input_sockets());
        }

        return res;
    }

    Iterable<BaseSocket> output_sockets() override {
        auto res = core::makeMultiIterable<BaseSocket>();

        for (auto c : getNode()->getConnectable()) {
            auto pin = NodeEditor::toPinGui<DataNodePin>(c);
            if(pin) res.add(pin->output_sockets());
        }

        return res;
    }

    const std::type_info & getOwnerType() override { return getNode()->getTypeInfo(); }

    core::ContainerContext * getContext() const override { return m_node->getContainerContext(); }

protected:
    ResizeAreaGui m_resize;
    core::BaseNode* m_node;

    virtual Vec4f getColor(NodeView * fw);
};

}

