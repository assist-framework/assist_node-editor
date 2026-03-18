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

    virtual core::BaseNode * getNode() const { return m_node; }

    float drawHeader(float size) override;

    void drawPins(NodeView * fw);

    void draw(NodeView * fw) override;

    void get_links(std::vector<LinkGui*> & links) override;

    void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void drawTreeMenu(NodeView * fw) override;

    const char * getName() const override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * fw) override;

    void draw_resize(NodeView * fw);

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

    Vec2d get_absolute_position() {
        auto pos = p_params.getValue().position;
        pos[1] += getHeaderSize()[1];
        auto current_context = m_node;

        while(auto parent_context = dynamic_cast<core::BaseNode*>(current_context->getContainerContext())) {
            if(auto gui = NodeEditor::toGui(parent_context)) {
                pos += gui->p_params.getValue().position;
                pos[1] += gui->getHeaderSize()[1];
            }

            current_context = parent_context;
        }

        return pos;
    }

protected:
    ResizeAreaGui m_resize;
    core::BaseNode* m_node;

    virtual Vec4f getColor(NodeView * fw);
};

}

