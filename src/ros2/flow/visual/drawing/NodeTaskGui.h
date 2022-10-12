#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>

namespace ros2::flow::visual {

class NodeTaskGui : public BaseNodeGui {
public:

    NodeTaskGui(flow::TaskNode * node, ImColor color = ImColor(255, 255, 255))
    : m_node(node)
    , Color(color)
    {
        m_show_temrinal = false;
    }

    virtual ~NodeTaskGui() { }

    std::string getName() override { return m_node->getName(); }

    void draw_node(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) override {
        builder.Begin(m_ID);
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

                if (data == NULL)
                    data = link->internalData().create<GuiPinData,TaskPinGuiInput>(link);

                data->draw(builder,0);
            }

            for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
                BaseDataLink * link = *it;
                auto data = link->internalData().get<GuiPinData>();

                if (data == NULL)
                    data = link->internalData().create<GuiPinData,TaskPinGuiOutput>(link);

                data->draw(builder,textWidth);
            }
        builder.End();

        if (m_show_temrinal)
            show_terminal();

    }

    void show_terminal() {
        if (!ImGui::Begin("Terminal", &m_show_temrinal)) {
            ImGui::End();
            return;
        }

        ImGui::End();
    }

    //nothing to do
    void validateConnections(ConnectionsList & c) {
        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            BaseDataLink * link = *it;
            auto data = link->internalData().create<GuiPinData,TaskPinGuiInput>(link);
            data->validateConnections(c);
        }

        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            BaseDataLink * link = *it;
            auto data = link->internalData().create<GuiPinData,TaskPinGuiInput>(link);
            data->validateConnections(c);
        }
    }

private:
    flow::BaseNode * getNode() override { return m_node; }

    flow::TaskNode * m_node;
    ImColor Color;
    ImVec2 Size;
    bool m_show_temrinal;
};

}

