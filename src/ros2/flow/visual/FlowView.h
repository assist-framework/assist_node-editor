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
#include <imgui_node_editor.h>
#include <ros2/flow/visual/MainWindow.h>

namespace ros2::flow::visual {

namespace ed = ax::NodeEditor;

class FlowView;
class Connection;

class GuiItem {
public:

    virtual void draw(FlowView *) = 0;

    virtual void save(const std::string & , FlowView *) {}

    virtual void load(const std::string & , FlowView *) {}

};

class FlowView {
public:

    FlowView(MainWindow * mw, Context * fc);

    virtual ~FlowView();

    void frame();

    void validateConnection(GuiPinData * src, GuiPinData * dst);

    std::set<std::shared_ptr<CommentGui> > & getComments() { return m_comments; }

    std::set<std::shared_ptr<Connection> > & getConnections() { return m_connections; }

    std::unordered_map<ros2::flow::BaseNode*,std::shared_ptr<BaseNodeGui> > & getComponents() { return m_nodes; }

    void save(const std::string & filename);

    void load(const std::string & filename);

    float & getAlpha() { return m_alpha; }

    ax::NodeEditor::EditorContext* getEditor() { return m_Editor; }

    Context * getContext() { return m_context; }

    const std::vector<ed::NodeId> & selectedNodes() { return m_selectedNodes; }

    float m_leftPaneWidth_1, m_rightPaneWidth_1;
    float m_leftPaneWidth_2, m_rightPaneWidth_2;
    float m_center_width;

    MainWindow * getWindow() { return m_mainWindow; }

private:

    BaseNodeGui * createGuiItem(flow::BaseNode * node);

    MainWindow * m_mainWindow;
    Context * m_context;
    ax::NodeEditor::EditorContext* m_Editor;
    std::vector<std::unique_ptr<GuiItem>> m_gui_items;

    float m_alpha;

    std::vector<ed::NodeId> m_selectedNodes;
//    std::vector<ed::LinkId> m_selectedLinks;

    std::set<std::shared_ptr<CommentGui> > m_comments;
    std::set<std::shared_ptr<Connection> > m_connections;
    std::unordered_map<ros2::flow::BaseNode*,std::shared_ptr<BaseNodeGui> > m_nodes;
};

}

