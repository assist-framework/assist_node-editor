#pragma once


#include <assist/core/model/Base.h>
#include <assist/core/type/Vec.h>
#include <assist/visual/node-editor.h>
#include <assist/core/model/Base.h>
#include <assist/visual/widget/WidgetData.h>
#include <assist/core/Context.h>
//#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>

namespace assist::visual {

template<class T>
class ResizeAreaGui : public NodeActionGui {
public:
    ResizeAreaGui(T * node)
    : m_node(node) {}

    void dragAction(NodeView * fw) override { m_node->dragAction(fw); }

    void resizeAction(NodeView * fw) override {
        ImGuiIO& io = ImGui::GetIO();

        if (m_click_time!=io.MouseClickedTime[0]) {
            ImVec2 mouse_click_pos = ed::ScreenToCanvas(io.MouseClickedPos[0]);
            const int CLICK_THRESHOLD = 5;

            ed::NodeId resize_id(this);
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

        m_node->resizeAction(fw);
    }

    void menuAction(NodeView * fw) override { m_node->menuAction(fw); }

    void doubleClickAction(NodeView * fw) override { m_node->doubleClickAction(fw); }

    void drawTreeMenu(NodeView * fw)  override { m_node->drawTreeMenu(fw); }

    ed::NodeId getId() const override { return m_node->getId(); }

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override { m_node->showInsight(beginHooverTime,hoover); }

    inline void draw_resize(const Vec2d & position, const Vec2d & size_resize) {
        ed::NodeId resize_id(this);
        if (ed::IsNodeSelected(resize_id)) {
            ed::SelectNode(m_node->getId(),true);
            ed::DeselectNode(resize_id);
        }

        ed::PushStyleColor(ed::StyleColor_GroupBorder, ImColor(0, 0, 0, 0));
        ed::PushStyleColor(ed::StyleColor_GroupBg, ImColor(0, 0, 0,0));
        ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 0);

        ed::BeginNode(resize_id);
        ed::SetNodePosition(resize_id, ImVec2(position[0],position[1]));

        auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetNodeBuilder();
        builder.m_IsGroup = true;
        ImGui::Dummy(ImVec2(size_resize[0]-ed::GetStyle().NodePadding.x-ed::GetStyle().NodePadding.z,
                            size_resize[1]-ed::GetStyle().NodePadding.y-ed::GetStyle().NodePadding.w));
//        builder.m_GroupBounds = ImRect(position, position + size_resize);
//        builder.m_GroupBounds.Floor();

        ed::EndNode();
    //	ImGui::PopStyleVar();
        ed::PopStyleColor();
        ed::PopStyleColor();
        ed::PopStyleVar();
    }


    T * m_node;
    double m_click_time;
    bool m_resizing[4];
};




template<class T>
class GoupAreaGui : public NodeActionGui {
public:
    GoupAreaGui(T * node)
    : m_node(node)
    , m_ID(this) {}

    void dragAction(NodeView * fw) override { m_node->dragAction(fw); }

    void resizeAction(NodeView * fw) override { m_node->dragAction(fw); }

    void menuAction(NodeView * fw) override { m_node->menuAction(fw); }

    void doubleClickAction(NodeView * fw) override { m_node->doubleClickAction(fw); }

    void drawTreeMenu(NodeView * fw)  override { m_node->drawTreeMenu(fw); }

    ed::NodeId getId() const override { return m_ID; }

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override { m_node->showInsight(beginHooverTime,hoover); }

    void draw_area() { return m_node->draw_area(); }

    T * m_node;
    ed::NodeId m_ID;
};

}

