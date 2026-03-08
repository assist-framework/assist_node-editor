#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/ResizeAreaGui.h>
#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

class NodeTaskGui : public GeneralNodeGui {
public:

    typedef std::shared_ptr<NodeTaskGui> SPtr;
    typedef std::weak_ptr<NodeTaskGui> WPtr;

    NodeTaskGui(core::TaskNode * node)
    : GeneralNodeGui(node)
    , m_node(node)
    {}

    void get_links(std::vector<LinkGui*> & links) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void drawTreeMenu(NodeView * fw) override;

    const char * getName() const override;

    void deleteNode() override;

    core::BaseNode * getNode() const override { return m_node; }

    std::string getInternalDataName() { return std::string("NodeTaskGui"); }

    void draw_resize(NodeView * fw);

    core::TaskNode * getTask() { return m_node; }

    Iterable<BaseSocket> input_sockets() {
        auto res = core::makeMultiIterable<BaseSocket>();

        for(auto* o : m_node->getDataOuts()) {
            if(auto pin = NodeEditor::toPinGui<DataOutPin>(o))
                res.add(pin->input_sockets());
        }
        for(auto* o : m_node->getLinks()) {
            if(auto pin = NodeEditor::toPinGui(o))
                res.add(pin->input_sockets());
        }
        for(auto* o : m_node->getTasks()) {
            if(auto pin = NodeEditor::toPinGui<DataTaskPinGui>(o))
                res.add(pin->input_sockets());
        }

        return res;
    }

    Iterable<BaseSocket> output_sockets() {
        auto res = core::makeMultiIterable<BaseSocket>();

        for(auto* o : m_node->getDataOuts()) {
            if(auto pin = NodeEditor::toPinGui<DataOutPin>(o))
                res.add(pin->output_sockets());
        }
        for(auto* o : m_node->getLinks()) {
            if(auto pin = NodeEditor::toPinGui(o))
                res.add(pin->output_sockets());
        }
        for(auto* o : m_node->getTasks()) {
            if(auto pin = NodeEditor::toPinGui<DataTaskPinGui>(o))
                res.add(pin->output_sockets());
        }

        return res;
    }

private:
    core::TaskNode * m_node;

protected:

    Vec4f getColor(NodeView * fw) override;
};

}

