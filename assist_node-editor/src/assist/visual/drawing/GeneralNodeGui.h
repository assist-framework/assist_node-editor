#pragma once

#include <node-editor.h>
#include <assist/core/model/nodes/TaskNode.h>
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

    virtual float drawHeader(BaseNodeViewer *fw, float size);

    void drawPins(BaseNodeViewer * fw);

    void draw(BaseNodeViewer * fw) override;

    void get_links(std::unordered_set<LinkGui*> & links) override;

    void resizeAction(BaseNodeViewer * fw) override;

    void doResizeAction(BaseNodeViewer * fw, Vec2d min_box, Vec2d max_box);

    void menuAction(BaseNodeViewer * fw) override;

    void doubleClickAction(BaseNodeViewer * /*fw*/) override;

    void drawTreeMenu(BaseNodeViewer * fw) override;

    const char * getName() const override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(BaseNodeViewer * fw) override;

    void renderWidget(int , BaseNodeViewer * ) override;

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

    const std::type_info & getOwnerType() override { return typeid(*m_node); }

    core::ContainerContext * getContext() const override { return m_node->getContainerContext(); }

protected:
    ResizeAreaGui m_resize;
    core::BaseNode* m_node;

    virtual Vec4f getColor(BaseNodeViewer *fw);
};

}

