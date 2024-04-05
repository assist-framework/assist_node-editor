#pragma once

#include <assist/core/model/GroupNode.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>

namespace assist::visual {

class GroupNodeGui : public BaseNodeGui {
public:

    typedef std::shared_ptr<GroupNodeGui> SPtr;
    typedef std::weak_ptr<GroupNodeGui> WPtr;

    GroupNodeGui(core::GroupNode::WPtr node)
    : m_node(node)
    , m_resize(this)
    , m_task_hovered(NULL) {}

    virtual ~GroupNodeGui() { }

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
        return NULL;
    }

    std::string getInternalDataName() { return std::string("GroupNodeGui"); }

    core::LocalTask * getHoveredTask() { return m_task_hovered; }

private:
    core::GroupNode::WPtr m_node;
    float m_right_column;
    ResizeArea m_resize;
    core::LocalTask * m_task_hovered;
};

}

