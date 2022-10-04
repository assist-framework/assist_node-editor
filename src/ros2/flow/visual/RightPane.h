#pragma once

#include <external_imgui.h>

#include <memory>
#include <ros2/flow/visual/FlowView.h>

namespace ros2::flow::visual {

class RightPane : public GuiItem {
public:

    bool Splitter(bool split_vertically, float thickness, float* size1, float* size2, float min_size1, float min_size2, float splitter_long_axis_size = -1.0f)
    {
        using namespace ImGui;
        ImGuiContext& g = *GImGui;
        ImGuiWindow* window = g.CurrentWindow;
        ImGuiID id = window->GetID("##Splitter1");
        ImRect bb;
        bb.Min = window->DC.CursorPos + (split_vertically ? ImVec2(*size1, 0.0f) : ImVec2(0.0f, *size1));
        bb.Max = bb.Min + CalcItemSize(split_vertically ? ImVec2(thickness, splitter_long_axis_size) : ImVec2(splitter_long_axis_size, thickness), 0.0f, 0.0f);
        return SplitterBehavior(bb, id, split_vertically ? ImGuiAxis_X : ImGuiAxis_Y, size1, size2, min_size1, min_size2, 0.0f);
    }


    void draw(FlowView * fw) override {
//        fw->m_leftPaneWidth_2 = ImGui::GetWindowWidth() - fw->m_leftPaneWidth_1 - 200;
        if (ed::GetSelectedObjectCount() == 0) return;

        ImGui::SetCursorPos(ImVec2(fw->m_leftPaneWidth_1 + fw->m_rightPaneWidth_1 + 24.0,0));

        Splitter(true, 4.0f, &fw->m_leftPaneWidth_2, &fw->m_rightPaneWidth_2, 50.0f, 50.0f);


        ImGui::SetCursorPos(ImVec2(fw->m_leftPaneWidth_1 + fw->m_rightPaneWidth_1 + fw->m_leftPaneWidth_2 + 32.0,0));

//        ImGui::SameLine(0.0f, 12.0f);
//        ImGui::BeginChild("Right pane");
//            ImGui::Text("Changed ");
//        ImGui::EndChild();
        ImGui::BeginHorizontal("Style Editor2");
        ImGui::Spring(0.0f, 0.0f);
        if (ImGui::Button("Zoom to Content"))
            ed::NavigateToContent();

        ImGui::Spring(0.0f);

//        if (ImGui::Button("Show Flow"))
//        {
//            for (auto& link : s_Links)
//                ed::Flow(link.ID);
//        }

        ImGui::Spring();
//        if (ImGui::Button("Edit Style"))
//            showStyleEditor = true;

        ImGui::EndHorizontal();


    }

};

}

