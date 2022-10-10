#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/drawing/PinGui.h>

namespace ros2::flow::visual {

class NodeTaskGui : public BaseNodeGui {
public:

    NodeTaskGui(flow::TaskNode * node, ImColor color = ImColor(255, 255, 255))
    : m_node(node)
    , ID(ed::NodeId(node))
    , Color(color)
    {}

    ed::NodeId getId() override { return ID; }

    std::string getName() override { return m_node->getName(); }

    void draw_node(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) override {
        builder.Begin(ID);
            builder.Header(Color);

                auto textWidth = ImGui::CalcTextSize(m_node->getName().c_str()).x;
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + textWidth * 0.5f - 20.0);
                ImGui::TextUnformatted("<Task>");
                ImGui::TextUnformatted(m_node->getName().c_str());
                ImGui::Dummy(ImVec2(0, 28));

            builder.EndHeader();

            for (auto it=m_node->getLinks().cbegin();it!=m_node->getLinks().cend();it++) {
                BaseDataLink * link = *it;

                if (link->isInput()) {
                    PinGui * gui = PinGui::getGuiData(link);
                    if (gui) gui->draw_pin_in(builder);
                }
            }

            for (auto it=m_node->getLinks().cbegin();it!=m_node->getLinks().cend();it++) {
                BaseDataLink * link = *it;

                if (link->isOutput()) {
                    PinGui * gui = PinGui::getGuiData(link);
                    if (gui) {
                        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + textWidth);
                        gui->draw_pin_out(builder);
                    }
                }
            }
        builder.End();
    }

    flow::TaskNode * m_node;
    ed::NodeId ID;
    ImColor Color;
    ImVec2 Size;
};

}

