#pragma once


#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/visual/FlowView.h>


namespace ros2::flow::visual {

/// Base class to draw a node
///
class BaseNodeGui : public flow::InternalDataContainer::InternalData {
public:

    virtual void draw_node(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) = 0;

    virtual ed::NodeId getId() = 0;

    virtual std::string getName() = 0;

    void draw_menu(bool isSelected) {
        ImGui::PushID(getId().AsPointer());
//            auto start = ImGui::GetCursorScreenPos();

//            if (const auto progress = GetTouchProgress(node.ID))
//            {
//                ImGui::GetWindowDrawList()->AddLine(
//                    start + ImVec2(-8, 0),
//                    start + ImVec2(-8, ImGui::GetTextLineHeight()),
//                    IM_COL32(255, 0, 0, 255 - (int)(255 * progress)), 4.0f);
//            }


        if (ImGui::Selectable((getName() + "##" + std::to_string(reinterpret_cast<uintptr_t>(getId().AsPointer()))).c_str(), &isSelected))
        {
            if (ImGui::GetIO().KeyCtrl)
            {
                if (isSelected)
                    ed::SelectNode(getId(), true);
                else
                    ed::DeselectNode(getId());
            }
            else
                ed::SelectNode(getId(), false);

            ed::NavigateToSelection();
        }
//            if (ImGui::IsItemHovered() && !node.State.empty())
//                ImGui::SetTooltip("State: %s", node.State.c_str());

        ImGui::PopID();
    }

    static BaseNodeGui * getGuiData(flow::BaseNode * node);

};

}

