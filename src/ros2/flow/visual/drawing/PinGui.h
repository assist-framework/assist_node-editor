#pragma once

#include <external_imgui-node-editor.h>

#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/Links.h>
#include <ros2/flow/visual/FlowView.h>


namespace ros2::flow::visual {

class PinGui : public flow::InternalDataContainer::InternalData {
public:

    PinGui(flow::BaseDataLink * link, ImColor color = ImColor(255, 255, 255))
    : m_link(link)
    , ID(ed::PinId(link))
    , Color(color)
    {}

    void draw_pin_in(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) {
        auto alpha = ImGui::GetStyle().Alpha;

        builder.Input(ID);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
        DrawPinIcon((int)(alpha * 255));

        ImGui::SameLine(0);

        if (!m_link->getName().empty()) {
            ImGui::TextUnformatted(m_link->getName().c_str());
        }

        ImGui::PopStyleVar();
        builder.EndInput();
    }

    void draw_pin_out(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) {
        auto alpha = ImGui::GetStyle().Alpha;



        builder.Output(ID);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        if (!m_link->getName().empty()) {
            ImGui::TextUnformatted(m_link->getName().c_str());
        }

        ImGui::SameLine(0);

        DrawPinIcon((int)(alpha * 255));

        ImGui::PopStyleVar();
        builder.EndOutput();
    }

    void DrawPinIcon(int alpha) {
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


        bool connected = m_link->isConnected();
        static const int s_PinIconSize = 24;
        ImColor color(255, 0, 0);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));
    }

    static PinGui * getGuiData(flow::BaseDataLink * node);

private:
    flow::BaseDataLink * m_link;
    ed::PinId ID;
    ImColor Color;
    ImVec2 Size;
};

}

