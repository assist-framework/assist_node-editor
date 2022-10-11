#pragma once

#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/DataNode.h>

#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>

namespace ros2::flow::visual {

class DataNodeLinkIn : public GuiPinData {
public:

    DataNodeLinkIn(flow::BaseDataNode * owner)
    : m_ID(this)
    , m_dataNode(owner) {}

    bool canConnect(GuiPinData * p) { return false; }

    void connect(GuiPinData * p) {}

    bool isConnected() { return false; }

    void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder,double w) override {
        auto alpha = ImGui::GetStyle().Alpha;

        ed::BeginPin(m_ID, ed::PinKind::Input);
//        ed::PinPivotAlignment(ImVec2(1.0f, 0.5f));
//        ed::PinPivotSize(ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        DrawPinIcon(255);

//        ImGui::PopStyleVar();
        ed::EndPin();
    }

private:
    ed::PinId m_ID;
    flow::BaseDataNode * m_dataNode;
};

class DataNodeLinkOut : public GuiPinData {
public:

    DataNodeLinkOut(flow::BaseDataNode * owner)
    : m_ID(this)
    , m_dataNode(owner) {}

    bool canConnect(GuiPinData * p) { return false; }

    void connect(GuiPinData * p) {}

    bool isConnected() { return false; }

    void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder,double w) override {
        auto alpha = ImGui::GetStyle().Alpha;

        ed::BeginPin(m_ID, ed::PinKind::Output);
        ed::PinPivotAlignment(ImVec2(1.0f, 0.5f));
        ed::PinPivotSize(ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        DrawPinIcon(255);

        ImGui::PopStyleVar();
        ed::EndPin();
    }

private:
    ed::PinId m_ID;
    flow::BaseDataNode * m_dataNode;
};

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

