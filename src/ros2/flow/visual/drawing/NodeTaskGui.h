#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>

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

    static PinGui * getGuiData(flow::BaseDataLink * datalink) {
        auto data = datalink->internalData().get<PinGui>();
        if (data) return data.get();


        std::shared_ptr<PinGui> res(new PinGui(datalink));
        datalink->internalData().set<PinGui>(res);
        return res.get();
    }

private:
    flow::BaseDataLink * m_link;
    ed::PinId ID;
    ImColor Color;
    ImVec2 Size;
};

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

