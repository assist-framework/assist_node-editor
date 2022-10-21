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
class Connection;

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

    GuiPinData * m_startLinkPin;
    GuiPinData * m_endLinkPin;

    std::vector<ed::NodeId> m_selectedNodes;
    std::vector<ed::LinkId> m_selectedLinks;

    void validateConnection(GuiPinData * src, GuiPinData * dst);

    std::set<std::shared_ptr<CommentGui> > & getComments() { return m_comments; }

    std::set<std::shared_ptr<Connection> > & getConnections() { return m_connections; }

    std::unordered_map<ros2::flow::BaseNode*,std::shared_ptr<BaseNodeGui> > & getComponents() { return m_nodes; }

private:
    BaseNodeGui * createGuiItem(flow::BaseNode * node);

    std::set<std::shared_ptr<CommentGui> > m_comments;
    std::set<std::shared_ptr<Connection> > m_connections;
    std::unordered_map<ros2::flow::BaseNode*,std::shared_ptr<BaseNodeGui> > m_nodes;
};

}

