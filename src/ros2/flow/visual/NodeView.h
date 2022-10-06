#pragma once

#include <ros2/flow/visual/FlowView.h>

#include <string>
#include <vector>
#include <map>
#include <algorithm>

#include <ros2/flow/visual/drawing/BaseNodeGui.h>

namespace ros2::flow::visual {

class NodeView : public GuiItem {
public:

    void draw(FlowView * fw) override {
//        fw->m_rightPaneWidth_1 = ImGui::GetWindowWidth() - fw->m_leftPaneWidth_1;

        ImGui::SetCursorPos(ImVec2(fw->m_leftPaneWidth_1+12.0f,0));
//        ImGui::SameLine(0.0f, 12.0f);

        unsigned width=ImGui::GetWindowWidth()-fw->m_leftPaneWidth_1-fw->m_rightPaneWidth_2-24;
        if (ed::GetSelectedObjectCount() == 0) width = 0;

        ed::Begin("Node editor", ImVec2(width, 0));
        {
            ax::NodeEditor::Utilities::BlueprintNodeBuilder builder(nullptr, 0, 0);

            for (auto it = fw->m_context->getObjects().cbegin();it!=fw->m_context->getObjects().cend();it++) {
                ros2::flow::Node * node = *it;

                BaseNodeGui * gui = BaseNodeGui::getGuiData(node);
                if (gui) gui->draw_node(builder);
            }
        }
    }

};

}
