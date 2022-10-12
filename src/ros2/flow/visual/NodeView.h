#pragma once

#include <ros2/flow/visual/FlowView.h>

#include <string>
#include <vector>
#include <map>
#include <algorithm>

#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/model/DataNode.h>

namespace ros2::flow::visual {

class NodeView : public GuiItem {
public:

    void draw(FlowView * fw) override {
        ImGui::SetCursorPos(ImVec2(fw->m_leftPaneWidth_1+12.0f,0));

        unsigned width=ImGui::GetWindowWidth()-fw->m_leftPaneWidth_1-fw->m_rightPaneWidth_2-24;
        if (ed::GetSelectedObjectCount() == 0) width = 0;

        //first we invalidate all connections
        m_connections.beginStep();

        ed::Begin("Node editor", ImVec2(width, 0));
        {
            ax::NodeEditor::Utilities::BlueprintNodeBuilder builder(nullptr, 0, 0);

            for (auto it = fw->m_context->getObjects().cbegin();it!=fw->m_context->getObjects().cend();it++) {
                ros2::flow::BaseNode * node = *it;

                BaseNodeGui * gui = BaseNodeGui::getGuiData(node);
                if (gui) {
                    gui->draw_node(builder);
                    gui->validateConnections(m_connections); //we validate all active connections
                }
            }
        }

        //first we invalidate all connections
        m_connections.endStep();

        m_connections.draw();
    }

private:
    ConnectionsList m_connections;
};

}
