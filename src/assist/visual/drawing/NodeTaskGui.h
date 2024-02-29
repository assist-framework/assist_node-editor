#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>

namespace assist::visual {

class NodeTaskGui : public BaseNodeGui {
public:

    typedef std::shared_ptr<NodeTaskGui> SPtr;
    typedef std::weak_ptr<NodeTaskGui> WPtr;

    NodeTaskGui(core::TaskNode::WPtr node)
    : m_node(node)
    , m_resize(this)
    , m_task_hovered(NULL) {}

    virtual ~NodeTaskGui() { }

    void drawHeader(NodeView * fw) override;

    void drawPins(NodeView * fw) override;

    Vec4f getColor(NodeView *fw) override;

    WidgetData::SPtr getWidget() override;

    void draw_links(const std::string & cid,NodeView * fw) override;

    void dragAction(const std::string & cid,NodeView * /*fw*/) override {
        auto pos = ed::GetNodePosition(getId());
        setPosition(cid,pos.x,pos.y);
    }

    core::BaseNode::WPtr getNode() override { return m_node; }

    ResizeArea * getResize() override {
        return &m_resize;
//        return NULL;
    }

    std::string getInternalDataName() { return std::string("NodeTaskGui"); }

    core::LocalTask * getHoveredTask() { return m_task_hovered; }

private:
    core::TaskNode::WPtr m_node;
    float m_right_column;
    ResizeArea m_resize;
    core::LocalTask * m_task_hovered;
};

}

