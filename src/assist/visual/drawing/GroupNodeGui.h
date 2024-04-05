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
    : m_node(node) {}

    virtual ~GroupNodeGui() { }

    void draw(const std::string & cid,NodeView * fw) override;

    void drawHeader(NodeView * fw) override;

    void drawPins(NodeView * fw) override;

    Vec4f getColor(NodeView *fw) override;

//    WidgetData::SPtr getWidget() override;

    void draw_links(const std::string & cid,NodeView * fw) override;

    void dragAction(const std::string & cid,NodeView * /*fw*/) override {
        auto pos = ed::GetNodePosition(getId());
        setPosition(cid,pos.x,pos.y);
    }

    void resizeAction(const std::string & /*cid*/,NodeView * /*fw*/) override;

    void selectAction(NodeView * /*fw*/) override {}

    core::BaseNode::WPtr getNode() override { return m_node; }

    std::string getInternalDataName() { return std::string("GroupNodeGui"); }

    void renderWidget(const std::string & , int ) override {}

private:
    core::GroupNode::WPtr m_node;
    float m_right_column;
    ImVec2 m_minimum_size;
    double m_click_time;
    bool m_resizing[4];
};

}

