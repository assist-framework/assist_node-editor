#pragma once

#include <memory>
#include <vector>
#include <functional>
#include <memory>

#include <ros2/flow/Context.h>
#include <ros2/flow/model/Links.h>
#include <external_imgui-node-editor.h>


namespace ros2::flow::visual {

namespace ed = ax::NodeEditor;

class FlowView;

class GuiItem {
public:

    virtual void draw(FlowView *) = 0;

};

class GuiPinData : public flow::InternalDataContainer::InternalData {
public:

    virtual bool canConnect(GuiPinData * p) = 0;

    virtual void connect(GuiPinData * p) = 0;

    virtual void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder,double w) = 0;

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

    ed::NodeId m_contextNodeId      = 0;
    ed::LinkId m_contextLinkId      = 0;
    ed::PinId  m_contextPinId       = 0;
//    bool m_createNewNode  = false;
//    Pin* m_newNodeLinkPin = nullptr;
    GuiPinData * m_startLinkPin     = nullptr;
    GuiPinData * m_endLinkPin     = nullptr;

};

}

