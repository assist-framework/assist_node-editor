#pragma once

#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/MenuNodeView.h>
#include <assist/visual/NodeView.h>

namespace assist::visual::menu {

class StyleEditor : public BaseMenuNodeEditor {
public:

    StyleEditor()
    {}

    void draw() {
        auto& editorStyle = ed::GetStyle();
//        editorStyle.NodeRounding = getView()->p_nodeRounding.getValue();
//        editorStyle.NodeBorderWidth = getView()->p_borderWidth.getValue();
//        editorStyle.SelectedNodeBorderWidth = getView()->p_selectionWidth.getValue();

        ImGui::TextUnformatted("Values");

        if (ImGui::Button("Reset to defaults"))
            editorStyle = ed::Style();

        ImGui::Spacing();

        ImGui::ColorEdit4("Task Color", getView()->get_task_color().data());
        ImGui::ColorEdit4("Data Color", getView()->get_data_color().data());
        ImGui::ColorEdit4("Group Color", getView()->get_group_color().data());
        ImGui::DragFloat("Resize Padding", &getView()->get_resizePadding(), 0.1f, 0.0f, 40.0f);
        ImGui::DragFloat("Node Rounding", &editorStyle.NodeRounding, 0.1f, 0.0f, 40.0f);
        ImGui::DragFloat("Border Width", &editorStyle.NodeBorderWidth, 0.02f, 0.0f, 15.0f);

        ImGui::DragFloat("Hovered Node Border Width", &editorStyle.HoveredNodeBorderWidth, 0.1f, 0.0f, 15.0f);
        ImGui::DragFloat("Selected Node Border Width", &editorStyle.SelectedNodeBorderWidth, 0.1f, 0.0f, 15.0f);

        ImGui::DragFloat("Pin Rounding", &editorStyle.PinRounding, 0.1f, 0.0f, 40.0f);
        ImGui::DragFloat("Pin Border Width", &editorStyle.PinBorderWidth, 0.1f, 0.0f, 15.0f);
        ImGui::DragFloat("Link Strength", &editorStyle.LinkStrength, 1.0f, 0.0f, 500.0f);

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

    }

    const char * name() const override { return "Style"; }

    void loadFromXml(core::helper::TreeElement::SPtr ) {}

    void saveToXml(core::helper::TreeElement::SPtr ) {}
};

}
