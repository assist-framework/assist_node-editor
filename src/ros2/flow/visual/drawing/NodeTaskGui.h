#pragma once

#include <ros2/flow/TaskNode.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/drawing/PinGuiData.h>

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
                ImGui::TextUnformatted(m_node->getName().c_str());
                ImGui::Dummy(ImVec2(0, 28));

            builder.EndHeader();

            for (auto it=m_node->getInput().cbegin();it!=m_node->getInput().cend();it++) {
                BaseDataLink * datalink = *it;

                PinGuiData * gui = PinGuiData::getGuiData(datalink);
                if (gui) gui->draw_pin_in(builder);
            }

            for (auto it=m_node->getOutput().cbegin();it!=m_node->getOutput().cend();it++) {
                BaseDataLink * datalink = *it;

                PinGuiData * gui = PinGuiData::getGuiData(datalink);
                if (gui) gui->draw_pin_out(builder);
            }
        builder.End();
    }

    flow::TaskNode * m_node;
    ed::NodeId ID;
    ImColor Color;
    ImVec2 Size;
};

}

