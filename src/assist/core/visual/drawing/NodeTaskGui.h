#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/core/visual/drawing/DataNodeGui.h>
#include <assist/core/visual/node-editor.h>


namespace assist::visual {



class NodeTaskGui : public BaseNodeGui {
public:

    NodeTaskGui(core::TaskNode::WPtr node)
    : m_node(node) {
        m_show_temrinal = false;
    }

    virtual ~NodeTaskGui() { }

    void draw(NodeView * fw) override;

    void draw_links(NodeView * fw) override;

    void show_terminal() {
        if (!ImGui::Begin("Terminal", &m_show_temrinal)) {
            ImGui::End();
            return;
        }

        ImGui::End();
    }

    void dragAction(NodeView * /*fw*/) override {
        auto pos = ed::GetNodePosition(getId());
        setPosition(pos.x,pos.y);
    }

    core::BaseNode::WPtr getNode() override { return m_node; }

private:
    core::TaskNode::WPtr m_node;
    float m_right_column;
    bool m_show_temrinal;
};

}

