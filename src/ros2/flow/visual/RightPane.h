#pragma once

#include <memory>
#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/WidgetFactory.h>

#include <ros2/flow/model/DataNode.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>

namespace ros2::flow::visual {

class RightPane : public GuiItem {
public:

    bool Splitter(bool split_vertically, float thickness, float* size1, float* size2, float min_size1, float min_size2, float splitter_long_axis_size = -1.0f)
    {
        using namespace ImGui;
        ImGuiContext& g = *GImGui;
        ImGuiWindow* window = g.CurrentWindow;
        ImGuiID id = window->GetID("##SplitterR");
        ImRect bb;
        bb.Min = window->DC.CursorPos + (split_vertically ? ImVec2(*size1, 0.0f) : ImVec2(0.0f, *size1));
        bb.Max = bb.Min + CalcItemSize(split_vertically ? ImVec2(thickness, splitter_long_axis_size) : ImVec2(splitter_long_axis_size, thickness), 0.0f, 0.0f);
        return SplitterBehavior(bb, id, split_vertically ? ImGuiAxis_X : ImGuiAxis_Y, size1, size2, min_size1, min_size2, 0.0f);
    }


    void draw(FlowView * fw) override {
        std::vector<ed::NodeId> selectedNodes;
        selectedNodes.resize(ed::GetSelectedObjectCount());
        int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));

        if (nodeCount == 0) {
            fw->m_center_width = 0;
            return;
        }

        selectedNodes.resize(nodeCount);

        fw->m_center_width = ImGui::GetWindowWidth()-fw->m_leftPaneWidth_1-fw->m_rightPaneWidth_2-24;

        ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth() - 624 + 12.0,0));

        Splitter(true, 4.0f, &fw->m_leftPaneWidth_2, &fw->m_rightPaneWidth_2, 50.0f, 50.0f);


        ImGui::SetCursorPos(ImVec2(ImGui::GetWindowWidth()-fw->m_rightPaneWidth_2-12,0));



        ImGui::BeginChild("Selected Components", ImVec2(fw->m_rightPaneWidth_2+12.0,0), true,
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoBringToFrontOnFocus);

        for (unsigned i = 0; i < selectedNodes.size(); ++i) {
            BaseNodeGui * node = selectedNodes[i].AsPointer<BaseNodeGui>();

            ImGui::Text("Node (%s)", node->getName().c_str());

            if (BaseDataNode * dn = dynamic_cast<BaseDataNode*>(node->getNode())) {
                ImGui::Text("DanaNode Value:");
                auto data = dn->internalData().get<WidgetData>();
                if (data) data->draw();
                else {
                    auto new_data = WidgetFactory::getFactory()->create(dn);
                    dn->internalData().set<WidgetData>(new_data);
                    new_data->draw();
                }
                ImGui::Separator();
            }

            ImGui::Indent();

            for (auto it=node->getNode()->getParams().cbegin();it!=node->getNode()->getParams().cend();it++) {
                flow::BaseParameter * params = *it;
                ImGui::Text("Params (%s)", params->getName().c_str());

                ImGui::Indent();

                auto data = params->internalData().get<WidgetData>();

                if (data == NULL) {
                    auto new_data = WidgetFactory::getFactory()->create(params);
                    params->internalData().set<WidgetData>(new_data);
                    data = new_data;
                }

                data->draw();

                ImGui::Unindent();
            }

            ImGui::Unindent();
            ImGui::Separator();
        }

        ImGui::EndChild();

//        ImGui::SameLine(0.0f, 12.0f);
//        ImGui::BeginChild("Right pane");
//            ImGui::Text("Changed ");
//        ImGui::EndChild();
//        ImGui::BeginHorizontal("Style Editor2");
//        ImGui::Spring(0.0f, 0.0f);
//        if (ImGui::Button("Zoom to Content"))
//            ed::NavigateToContent();

//        ImGui::Spring(0.0f);

//        if (ImGui::Button("Show Flow"))
//        {
//            for (auto& link : s_Links)
//                ed::Flow(link.ID);
//        }

//        ImGui::Spring();
//        if (ImGui::Button("Edit Style"))
//            showStyleEditor = true;

//        ImGui::EndHorizontal();


    }

};

}

