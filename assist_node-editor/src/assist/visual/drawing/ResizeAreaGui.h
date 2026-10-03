#pragma once


#include <node-editor.h>
#include <assist/core/model/Base.h>
#include <assist/core/type/Vec.h>
#include <assist/core/model/Base.h>
#include <assist/visual/widget/WidgetData.h>
#include <assist/core/model/Context.h>
#include <assist/visual/drawing/BaseNodeGui.h>

namespace assist::visual {

class ResizeAreaGui : public NodeActionGui {
public:
    ResizeAreaGui(BaseNodeGui * node)
    : m_node(node), m_click_time(-1.0), m_resizing{false, false, false, false} {}

    void dragAction(BaseNodeViewer * fw, Vec2d displacement) override { m_node->dragAction(fw, displacement); }

    void resizeAction(BaseNodeViewer * fw) override {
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

    void menuAction(BaseNodeViewer * fw) override { m_node->menuAction(fw); }

    void doubleClickAction(BaseNodeViewer * fw) override { m_node->doubleClickAction(fw); }

    void drawTreeMenu(BaseNodeViewer * fw)  override { m_node->drawTreeMenu(fw); }

    ed::NodeId getId() const override { return m_node->getId(); }

    inline void draw_resize(float size_padding) {
        auto pos = ed::GetNodePosition(m_node->getId());
        auto s = ed::GetNodeSize(m_node->getId());
        draw_resize(size_padding,pos,s);
    }

    inline void draw_resize(float size_padding,ImVec2 pos,ImVec2 s) {
        ed::NodeId resize_id(this);
        if (ed::IsNodeSelected(resize_id)) {
            ed::SelectNode(m_node->getId(),true);
            ed::DeselectNode(resize_id);
        }

        ImVec2 padding(size_padding,size_padding);
        const ImVec4 nodePadding = ed::GetStyle().NodePadding;
        const ImVec2 outerSize = s + padding * 2.0f;
        const ImVec2 contentSize(std::max(1.0f, outerSize.x - nodePadding.x - nodePadding.z),
                                 std::max(1.0f, outerSize.y - nodePadding.y - nodePadding.w));

        ed::PushStyleColor(ed::StyleColor_GroupBorder, ImColor(0, 0, 0, 0));
        ed::PushStyleColor(ed::StyleColor_GroupBg, ImColor(0, 0, 0, 0));
        ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 0);
        ed::PushStyleVar(ed::StyleVar_GroupBorderWidth, 10);

        ed::SetNodePosition(resize_id, pos - padding);
        // Keep the transparent resize proxy behind the real node: the body of
        // the visible node remains draggable/hoverable, while only the exposed
        // proxy border captures resize gestures.
        ed::SetNodeZPosition(resize_id, ed::GetNodeZPosition(m_node->getId()) - 1.0f);
        ed::SetNodeSize(resize_id, outerSize);
        ed::SetNodeInvisible(resize_id, true);
        ed::BeginNode(resize_id);
        ed::Group(outerSize);
        ImGui::Dummy(contentSize);
        ed::EndNode();

        ed::PopStyleColor();
        ed::PopStyleColor();
        ed::PopStyleVar();
        ed::PopStyleVar();
    }

    BaseNodeGui * m_node;
    double m_click_time;
    bool m_resizing[4];
};

}
