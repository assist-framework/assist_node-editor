#pragma once

#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/DataNode.h>

#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>

namespace ros2::flow::visual {

class DataNodeLinkIn : public BaseDataLink {
public:

    DataNodeLinkIn(flow::BaseDataNode * owner)
    : BaseDataLink(BaseDataLink::InitLink(this,"out","out link", owner))
    , m_ID(this)
    , m_dataNode(owner) {}

    bool isConnected() override {}

    bool canConnect(BaseData * l) override {}

    void connect(BaseData * l) override {}

    inline ed::PinId getId() { return m_ID; }

private:
    ed::PinId m_ID;
    flow::BaseDataNode * m_dataNode;
};

class DataNodeLinkOut : public BaseDataLink {
public:

    DataNodeLinkOut(flow::BaseDataNode * owner)
    : BaseDataLink(BaseDataLink::InitLink(this,"out","out link", owner))
    , m_ID(this)
    , m_dataNode(owner) {}

    bool isConnected() override {
        return m_dataNode->isConnected();
    }

    bool canConnect(BaseData * l) override {}

    void connect(BaseData * l) override {}

    inline ed::PinId getId() { return m_ID; }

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

        auto alpha = ImGui::GetStyle().Alpha;

//        float beginY = ImGui::GetCursorPosY() + 10;

//        ImGui::SetCursorPosY(beginY);

        ed::BeginPin(m_input.getId(), ed::PinKind::Input);
//        ed::PinPivotAlignment(ImVec2(1.0f, 0.5f));
//        ed::PinPivotSize(ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        DrawPinIcon(m_input.isConnected(), 255);

//        ImGui::PopStyleVar();
        ed::EndPin();

        ImGui::SameLine();

//        ImGui::BeginVertical("Vertical Data", ImVec2(0, 28));

//        auto textWidth = ImGui::CalcTextSize(m_data->getName().c_str()).x;
//        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + textWidth * 0.5f - 20.0);

        ImGui::TextUnformatted((std::string("<Data>\n") + m_data->getName()).c_str());

//        ImGui::EndVertical();

        ImGui::SameLine();

        ed::BeginPin(m_output.getId(), ed::PinKind::Output);
        ed::PinPivotAlignment(ImVec2(1.0f, 0.5f));
        ed::PinPivotSize(ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        DrawPinIcon(m_output.isConnected(), 255);

        ImGui::PopStyleVar();
        ed::EndPin();


        builder.EndHeader();
        builder.End();
    }

    void DrawPinIcon(bool connected, int alpha) {
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;
//        ImColor  color = GetIconColor(pin.Type);
//        color.Value.w = alpha / 255.0f;
//        switch (pin.Type)
//        {
//            case PinType::Flow:     iconType = IconType::Flow;   break;
//            case PinType::Bool:     iconType = IconType::Circle; break;
//            case PinType::Int:      iconType = IconType::Circle; break;
//            case PinType::Float:    iconType = IconType::Circle; break;
//            case PinType::String:   iconType = IconType::Circle; break;
//            case PinType::Object:   iconType = IconType::Circle; break;
//            case PinType::Function: iconType = IconType::Circle; break;
//            case PinType::Delegate: iconType = IconType::Square; break;
//            default:
//                return;
//        }


//        bool connected = m_data->isConnected();
        static const int s_PinIconSize = 24;
        ImColor color(255, 0, 0);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));
    }


    flow::BaseDataNode * m_data;
    DataNodeLinkIn m_input;
    DataNodeLinkOut m_output;

    ed::NodeId ID;
    ImColor Color;
    ImVec2 Size;
};

}

