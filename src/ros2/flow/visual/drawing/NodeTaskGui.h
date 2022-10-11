#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>

namespace ros2::flow::visual {

class TaskPinGuiInput : public GuiPinData {
public:

    TaskPinGuiInput(flow::BaseDataLink * link)
    : m_link(link)
    , ID(ed::PinId(link)) {}

    bool canConnect(GuiPinData * p) { return false; }

    void connect(GuiPinData * p) {}

    bool isConnected() { return false; }

    void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder,double w) override {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + w);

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

protected:
    flow::BaseDataLink * m_link;
    ed::PinId ID;
};


class TaskPinGuiOutput : public GuiPinData {
public:

    TaskPinGuiOutput(flow::BaseDataLink * link)
    : m_link(link)
    , ID(ed::PinId(link)) {}

    bool canConnect(GuiPinData * p) { return false; }

    void connect(GuiPinData * p) {}

    bool isConnected() { return false; }

    void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder,double w) override {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + w);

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

protected:
    flow::BaseDataLink * m_link;
    ed::PinId ID;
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

            for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
                BaseDataLink * link = *it;
                auto data = link->internalData().get<GuiPinData>();

                if (data == NULL) {
                    TaskPinGuiInput * new_data = new TaskPinGuiInput(link);
                    link->internalData().set<GuiPinData>(new_data);
                    data = new_data;
                }

                data->draw(builder,0);
            }

            for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
                BaseDataLink * link = *it;
                auto data = link->internalData().get<GuiPinData>();

                if (data == NULL) {
                    TaskPinGuiOutput * new_data = new TaskPinGuiOutput(link);
                    link->internalData().set<GuiPinData>(new_data);
                    data = new_data;
                }

                data->draw(builder,textWidth);
            }
        builder.End();
    }

    flow::TaskNode * m_node;
    ed::NodeId ID;
    ImColor Color;
    ImVec2 Size;
};

}

