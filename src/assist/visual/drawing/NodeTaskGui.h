#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>

namespace assist::visual {

class NodeTaskGui : public BaseNodeGui {
public:

    typedef std::shared_ptr<NodeTaskGui> SPtr;
    typedef std::weak_ptr<NodeTaskGui> WPtr;

    class ResizeArea : public NodeActionGui {
    public:
        ResizeArea(NodeTaskGui * node)
        : m_node(node) {}

        void dragAction(const std::string & cid,NodeView * fw) override { m_node->dragAction(cid,fw); }

        void resizeAction(const std::string & cid,NodeView * fw) override { m_node->resizeAction(cid,fw); }

//        void selectAction(NodeView * fw) override { m_node->selectAction(fw); }

        NodeTaskGui * m_node;
    };

    NodeTaskGui(core::TaskNode::WPtr node)
    : m_node(node)
    , m_task_hovered(NULL)
    , m_resize(this) {}

    virtual ~NodeTaskGui() { }

    void drawHeader(NodeView * fw) override;

    void drawPins(NodeView * fw) override;

    Vec4f getColor(NodeView *fw) override;

    void draw(const std::string & cid,NodeView * fw) override;

    void draw_links(const std::string & cid,NodeView * fw) override;

    void dragAction(const std::string & cid,NodeView * /*fw*/) override;

    void resizeAction(const std::string & cid,NodeView * /*fw*/) override {
        ImGuiIO& io = ImGui::GetIO();

        auto it=m_params.find(cid);
        if (it == m_params.cend()) return;
        ContextParam & params = it->second;

        Vec2d & pos = params.position;
        Vec2d & size = params.size;
        ImVec2 mouse_pos = ed::ScreenToCanvas(ImGui::GetMousePos());

        if (m_click_time!=io.MouseClickedTime[0]) {
            ImVec2 mouse_click_pos = ed::ScreenToCanvas(io.MouseClickedPos[0]);
            const int CLICK_THRESHOLD = 5;

            ed::NodeId resize_id(&m_resize);
            ImVec2 nodePos = ed::GetNodePosition(resize_id);
            ImVec2 nodeSize = ed::GetNodeSize(resize_id);
//            ImVec2 nodePos = ed::GetNodePosition(m_ID);
//            ImVec2 nodeSize = ed::GetNodeSize(m_ID);

            m_resizing[0] = fabs(mouse_click_pos[0]-nodePos[0])<CLICK_THRESHOLD;
            m_resizing[1] = fabs(mouse_click_pos[1]-nodePos[1])<CLICK_THRESHOLD;
            m_resizing[2] = fabs(mouse_click_pos[0]-(nodePos[0]+nodeSize[0]))<CLICK_THRESHOLD;
            m_resizing[3] = fabs(mouse_click_pos[1]-(nodePos[1]+nodeSize[1]))<CLICK_THRESHOLD;
            m_click_time = io.MouseClickedTime[0];
        }

        if (m_resizing[0]) {
            size[0] = pos[0] - mouse_pos[0]  + size[0];
            pos = Vec2d(mouse_pos[0],pos[1]);
        }

        if (m_resizing[1]) {
            size[1] = pos[1] - mouse_pos[1] + size[1];
            pos = Vec2d(pos[0],mouse_pos[1]);
        }

        if (m_resizing[2]) {
            size[0] = mouse_pos[0] - pos[0];
        }

        if (m_resizing[3]) {
            size[1] = mouse_pos[1] - pos[1];
        }

        if (size[0] < m_minimum_size[0]) size[0] = m_minimum_size[0];
        if (size[1] < m_minimum_size[1]) size[1] = m_minimum_size[1];

//            m_node->resize(cid, size[0], size[1]);
    }

//    void selectAction(NodeView * /*fw*/) override {}

    core::BaseNode::WPtr getNode() override { return m_node; }

    std::string getInternalDataName() { return std::string("NodeTaskGui"); }

    core::LocalTask * getHoveredTask() { return m_task_hovered; }

    void draw_resize(const std::string & cid, NodeView * fw);

    void renderWidget(const std::string & , int ,NodeView * ) override ;

private:
    core::TaskNode::WPtr m_node;
    float m_right_column;
    core::LocalTask * m_task_hovered;
    ImVec2 m_minimum_size;
    double m_click_time;
    bool m_resizing[4];
    ResizeArea m_resize;

};

}

