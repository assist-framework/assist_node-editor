#pragma once

#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <ros2/flow/model/BaseNode.h>

#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>

namespace ros2::flow::visual {

class LeftPane : public GuiItem {
public:

    void ShowStyleEditor(bool* show = nullptr) {
        if (!ImGui::Begin("Style", show))
        {
            ImGui::End();
            return;
        }

        auto paneWidth = ImGui::GetContentRegionAvailWidth();

        auto& editorStyle = ed::GetStyle();
        ImGui::BeginHorizontal("Style buttons", ImVec2(paneWidth, 0), 1.0f);
        ImGui::TextUnformatted("Values");

        if (ImGui::Button("Reset to defaults"))
            editorStyle = ed::Style();

        ImGui::EndHorizontal();
        ImGui::Spacing();
        ImGui::DragFloat4("Node Padding", &editorStyle.NodePadding.x, 0.1f, 0.0f, 40.0f);
        ImGui::DragFloat("Node Rounding", &editorStyle.NodeRounding, 0.1f, 0.0f, 40.0f);
        ImGui::DragFloat("Node Border Width", &editorStyle.NodeBorderWidth, 0.1f, 0.0f, 15.0f);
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

        static ImGuiColorEditFlags edit_mode = ImGuiColorEditFlags_RGB;
        ImGui::BeginHorizontal("Color Mode", ImVec2(paneWidth, 0), 1.0f);
//        ImGui::TextUnformatted("Filter Colors");
//        ImGui::RadioButton("RGB", &edit_mode, ImGuiColorEditFlags_RGB);
//        ImGui::RadioButton("HSV", &edit_mode, ImGuiColorEditFlags_HSV);
//        ImGui::RadioButton("HEX", &edit_mode, ImGuiColorEditFlags_HEX);
        ImGui::EndHorizontal();

        static ImGuiTextFilter filter;
        filter.Draw("", paneWidth);

        ImGui::Spacing();

        ImGui::PushItemWidth(-160);
        for (int i = 0; i < ed::StyleColor_Count; ++i)
        {
            auto name = ed::GetStyleColorName((ed::StyleColor)i);
            if (!filter.PassFilter(name))
                continue;

            ImGui::ColorEdit4(name, &editorStyle.Colors[i].x, edit_mode);
        }
        ImGui::PopItemWidth();

        ImGui::End();
    }

    void draw_node_menu(ed::NodeId id, bool isSelected) {
        ros2::flow::BaseNode * node = id.AsPointer<ros2::flow::BaseNode>();

        ImGui::PushID(node);
//            auto start = ImGui::GetCursorScreenPos();

//            if (const auto progress = GetTouchProgress(node.ID))
//            {
//                ImGui::GetWindowDrawList()->AddLine(
//                    start + ImVec2(-8, 0),
//                    start + ImVec2(-8, ImGui::GetTextLineHeight()),
//                    IM_COL32(255, 0, 0, 255 - (int)(255 * progress)), 4.0f);
//            }


        if (ImGui::Selectable(node->getName().c_str(), &isSelected))
        {
            if (ImGui::GetIO().KeyCtrl)
            {
                if (isSelected)
                    ed::SelectNode(id, true);
                else
                    ed::DeselectNode(id);
            }
            else
                ed::SelectNode(id, false);

            ed::NavigateToSelection();
        }
//            if (ImGui::IsItemHovered() && !node.State.empty())
//                ImGui::SetTooltip("State: %s", node.State.c_str());

        ImGui::PopID();
    }

    void ShowLeftPane(FlowView * fw, float paneWidth) {
//        auto& io = ImGui::GetIO();


        ImGui::BeginChild("Selection", ImVec2(paneWidth, 0));

        paneWidth = ImGui::GetContentRegionAvailWidth();

        static bool showStyleEditor = false;
        ImGui::BeginHorizontal("Style Editor", ImVec2(paneWidth, 0));
        if (ImGui::Button("Zoom to Content"))
            ed::NavigateToContent();

//        if (ImGui::Button("Show Flow"))
//        {
//            for (auto& link : s_Links)
//                ed::Flow(link.ID);
//        }

        if (ImGui::Button("Edit Style"))
            showStyleEditor = true;

        ImGui::EndHorizontal();

        if (showStyleEditor)
            ShowStyleEditor(&showStyleEditor);

        std::vector<ed::NodeId> selectedNodes;
        std::vector<ed::LinkId> selectedLinks;
        selectedNodes.resize(ed::GetSelectedObjectCount());
        selectedLinks.resize(ed::GetSelectedObjectCount());

        int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
        int linkCount = ed::GetSelectedLinks(selectedLinks.data(), static_cast<int>(selectedLinks.size()));

        selectedNodes.resize(nodeCount);
        selectedLinks.resize(linkCount);

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(paneWidth, ImGui::GetTextLineHeight()),
            ImColor(ImGui::GetStyle().Colors[ImGuiCol_HeaderActive]), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Spacing(); ImGui::SameLine();
        ImGui::TextUnformatted("Nodes");
        ImGui::Indent();

        auto nodes = fw->m_context->getObjects();
        for (auto it=nodes.cbegin();it!=nodes.cend();it++) {
            ros2::flow::BaseNode * node = *it;

//            BaseNodeGui * gui = BaseNodeGui::getGuiData(node);
//            if (gui) {
            ed::NodeId id(node);

            draw_node_menu(id,
                           std::find(selectedNodes.begin(), selectedNodes.end(), id) != selectedNodes.end());
//            }
        }

        ImGui::Unindent();

//        static int changeCount = 0;

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(paneWidth, ImGui::GetTextLineHeight()),
            ImColor(ImGui::GetStyle().Colors[ImGuiCol_HeaderActive]), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Spacing(); ImGui::SameLine();
        ImGui::TextUnformatted("Selection");

//        ImGui::BeginHorizontal("Selection Stats", ImVec2(paneWidth, 0));
//        ImGui::Text("Changed %d time%s", changeCount, changeCount > 1 ? "s" : "");
        if (ImGui::Button("Deselect All"))
            ed::ClearSelection();

//        ImGui::EndHorizontal();
        ImGui::Indent();
        for (int i = 0; i < nodeCount; ++i) ImGui::Text("Node (%p)", selectedNodes[i].AsPointer());
        for (int i = 0; i < linkCount; ++i) ImGui::Text("Link (%p)", selectedLinks[i].AsPointer());
        ImGui::Unindent();

//        if (ImGui::IsKeyPressed(ImGui::GetKeyIndex(ImGuiKey_Z)))
//            for (auto& link : s_Links)
//                ed::Flow(link.ID);

//        if (ed::HasSelectionChanged())
//            ++changeCount;

        ImGui::EndChild();
    }

    bool Splitter(bool split_vertically, float thickness, float* size1, float* size2, float min_size1, float min_size2, float splitter_long_axis_size = -1.0f)
    {
        using namespace ImGui;
        ImGuiContext& g = *GImGui;
        ImGuiWindow* window = g.CurrentWindow;
        ImGuiID id = window->GetID("##Splitter");
        ImRect bb;
        bb.Min = window->DC.CursorPos + (split_vertically ? ImVec2(*size1, 0.0f) : ImVec2(0.0f, *size1));
        bb.Max = bb.Min + CalcItemSize(split_vertically ? ImVec2(thickness, splitter_long_axis_size) : ImVec2(splitter_long_axis_size, thickness), 0.0f, 0.0f);
        return SplitterBehavior(bb, id, split_vertically ? ImGuiAxis_X : ImGuiAxis_Y, size1, size2, min_size1, min_size2, 0.0f);
    }

    void draw(FlowView * fw) override {
        Splitter(true, 4.0f, &fw->m_leftPaneWidth_1, &fw->m_rightPaneWidth_1, 50.0f, 50.0f);
        ShowLeftPane(fw, fw->m_leftPaneWidth_1 - 4.0f);
    }

};

}

