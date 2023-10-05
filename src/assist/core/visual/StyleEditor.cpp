#include <assist/core/visual/StyleEditor.h>
#include <assist/core/visual/NodeView.h>

namespace assist::visual {

StyleEditor::StyleEditor(NodeView * view)
: m_showStyleEditor(false)
, m_styleEditorChanded(false) {
    view->p_nodeRounding.addCallback([this](){
        m_styleEditorChanded = true;
    });
    view->p_borderWidth.addCallback([this](){
        m_styleEditorChanded = true;
    });

}

void StyleEditor::draw(NodeView * view) {
    if(ImGui::Button("Edit Style")) {
        m_showStyleEditor = true;
    }

    auto& editorStyle = ed::GetStyle();
    if(m_styleEditorChanded)
    {
        editorStyle.NodeBorderWidth = view->p_borderWidth.getValue();
        editorStyle.NodeRounding = view->p_nodeRounding.getValue();
        m_styleEditorChanded = false;
    }

    if (!m_showStyleEditor) return;

    if (!ImGui::Begin("Style", &m_showStyleEditor))
    {
        ImGui::End();
        return;
    }

    ImGui::TextUnformatted("Values");

    if (ImGui::Button("Reset to defaults"))
        editorStyle = ed::Style();

    ImGui::Spacing();

    if (ImGui::DragFloat("Alpha", &view->p_alpha.beginEdit(), 0.01f, 0.0f, 1.0f))
        view->p_alpha.endEdit();

    if (ImGui::ColorEdit4("Task Color", &view->p_task_color.beginEdit().Value.x))
        view->p_task_color.endEdit();

    if (ImGui::ColorEdit4("Data Color", &view->p_data_color.beginEdit().Value.x))
        view->p_data_color.endEdit();

    if (ImGui::DragFloat("Resize Padding", &view->p_resizePadding.beginEdit(), 0.1f, 0.0f, 40.0f))
        view->p_resizePadding.endEdit();

    if (ImGui::DragFloat("Node Rounding", &view->p_nodeRounding.beginEdit(), 0.1f, 0.0f, 40.0f))
        view->p_nodeRounding.endEdit();

    if (ImGui::DragFloat("Border Width", &view->p_borderWidth.beginEdit(), 0.02f, 0.0f, 15.0f))
        view->p_borderWidth.endEdit();

//        ImGui::DragFloat4("Node Padding", &editorStyle.NodePadding.x, 0.1f, 0.0f, 40.0f);
    ImGui::DragFloat("Hovered Node Border Width", &editorStyle.HoveredNodeBorderWidth, 0.1f, 0.0f, 15.0f);
    ImGui::DragFloat("Selected Node Border Width", &editorStyle.SelectedNodeBorderWidth, 0.1f, 0.0f, 15.0f);
    ImGui::DragFloat("Pin Rounding", &editorStyle.PinRounding, 0.1f, 0.0f, 40.0f);
    ImGui::DragFloat("Pin Border Width", &editorStyle.PinBorderWidth, 0.1f, 0.0f, 15.0f);
    ImGui::DragFloat("Link Strength", &editorStyle.LinkStrength, 1.0f, 0.0f, 500.0f);
    //ImVec2  SourceDirection;
    //ImVec2  TargetDirection;
    ImGui::DragFloat("Scroll Duration", &editorStyle.ScrollDuration, 0.001f, 0.0f, 2.0f);
    ImGui::DragFloat("Flow Marker Distance", &editorStyle.FlowMarkerDistance, 1.0f, 1.0f, 200.0f);
    ImGui::DragFloat("Flow Speed", &editorStyle.FlowSpeed, 1.0f, 1.0f, 2000.0f);
    ImGui::DragFloat("Flow Duration", &editorStyle.FlowDuration, 0.001f, 0.0f, 5.0f);
    //ImVec2  PivotAlignment;
    //ImVec2  PivotSize;
    //ImVec2  PivotScale;
    //float   PinCorners;
    //float   PinRadius;
    //float   PinArrowSize;
    //float   PinArrowWidth;
    ImGui::DragFloat("Group Rounding", &editorStyle.GroupRounding, 0.1f, 0.0f, 40.0f);
    ImGui::DragFloat("Group Border Width", &editorStyle.GroupBorderWidth, 0.1f, 0.0f, 15.0f);

    ImGui::Separator();

//        static ImGuiTextFilter filter;
//        filter.Draw("", 0);

    ImGui::Spacing();

    ImGui::PushItemWidth(-160);
    for (int i = 0; i < ed::StyleColor_Count; ++i)
    {
        auto name = ed::GetStyleColorName((ed::StyleColor)i);
//            if (!filter.PassFilter(name))
//                continue;

        ImGui::ColorEdit4(name, &editorStyle.Colors[i].x);
    }
    ImGui::PopItemWidth();

    ImGui::End();
}

}
