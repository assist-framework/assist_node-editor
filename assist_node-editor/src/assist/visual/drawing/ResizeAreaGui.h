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
    : m_node(node), m_resizing{false, false, false, false} {}

    void dragAction(BaseNodeViewer * fw, Vec2d displacement) override { m_node->dragAction(fw, displacement); }

    void resizeAction(BaseNodeViewer * fw) override {
        // Do not re-hit-test the border with a second, smaller threshold. The
        // backend already chose the exact resize edges when it showed the cursor
        // and started SizeAction; consuming that mask makes capture guaranteed.
        const int edges = ed::GetActiveResizeEdges(ed::NodeId(this));
        if (edges) {
            m_resizing[0] = (edges & 1) != 0;
            m_resizing[1] = (edges & 2) != 0;
            m_resizing[2] = (edges & 4) != 0;
            m_resizing[3] = (edges & 8) != 0;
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

        // Widget contents consume nearly the complete visible node. Keep a
        // comfortably exposed resize ring outside that content so controls do
        // not win the edge gesture before the resize proxy can capture it.
        const float hitPadding = std::max(8.0f, size_padding);
        ImVec2 padding(hitPadding, hitPadding);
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
    bool m_resizing[4];
};

}
