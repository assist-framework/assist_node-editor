#pragma once

#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/DataNode.h>

#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/drawing/PinGui.h>

namespace ros2::flow::visual {

class DataNodeGui : public BaseNodeGui {
public:
    DataNodeGui(flow::BaseDataNode * node, ImColor color = ImColor(255, 0, 0))
    : m_data(node)
    , m_input(node)
    , m_output(node)
    , ID(ed::NodeId(node))
    , Color(color)
    {}

    ed::NodeId getId() override { return ID; }

    std::string getName() override { return m_data->getName(); }

    void draw_node(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) override {
        builder.Begin(ID);
        builder.Header(Color);

        m_input.draw(builder,0);

        ImGui::SameLine();

        ImGui::TextUnformatted((std::string("<Data>\n") + m_data->getName()).c_str());

        ImGui::SameLine();

        m_output.draw(builder,0);

        builder.EndHeader();
        builder.End();
    }

    flow::BaseDataNode * m_data;
    DataNodeLinkIn m_input;
    DataNodeLinkOut m_output;

    ed::NodeId ID;
    ImColor Color;
    ImVec2 Size;
};

}

