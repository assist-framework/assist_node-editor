#pragma once

#include <memory>
#include <vector>
#include <functional>
#include <memory>

#include <ros2/flow/Context.h>
#include <ros2/flow/model/Links.h>
#include <external_imgui-node-editor.h>
#include <ros2/flow/visual/drawing/PinGui.h>
#include <ros2/flow/visual/drawing/CommentGui.h>
#include <ros2/flow/graphics/GraphicsData.h>

namespace ros2::flow::visual {

namespace ed = ax::NodeEditor;

class FlowView;

class GuiItem {
public:

    virtual void draw(FlowView *) = 0;

};

class FlowView {
public:

    FlowView(Context * fc);

    virtual ~FlowView();

    void frame();

    Context * m_context;
    ax::NodeEditor::EditorContext* m_Editor;
    std::vector<std::unique_ptr<GuiItem>> m_gui_items;

    float m_leftPaneWidth_1, m_rightPaneWidth_1;
    float m_leftPaneWidth_2, m_rightPaneWidth_2;

    float m_center_width;

    float Alpha;

//    ed::NodeId m_contextNodeId;
//    ed::LinkId m_contextLinkId;
//    ed::PinId  m_contextPinId;

    GuiPinData * m_startLinkPin;
    GuiPinData * m_endLinkPin;

    std::vector<ed::NodeId> m_selectedNodes;
    std::vector<ed::LinkId> m_selectedLinks;

    std::set<CommentGui*> m_comments;

    ros2::flow::graphics::GraphicsObject::Instance * getGuiNode(ros2::flow::BaseNode * node);
};

}

