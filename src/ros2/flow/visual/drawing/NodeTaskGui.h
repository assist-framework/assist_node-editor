#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>

namespace ros2::flow::visual {

class NodeTaskGui : public BaseNodeGui {
public:

    NodeTaskGui(flow::TaskNode * node, ImColor color = ImColor(40, 40, 40))
    : m_node(node)
    , Color(color)
    {
        m_show_temrinal = false;
    }

    virtual ~NodeTaskGui() { }

    std::string getName() override { return m_node->getName(); }

    void draw(FlowView * fw) override {
        auto size = ed::GetNodeSize(m_ID);

        auto alpha = fw->Alpha;
        ed::PushStyleColor(ed::StyleColor_NodeBg, Color);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        ed::BeginNode(m_ID);

        auto textWidth = ImGui::CalcTextSize(m_node->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - ImGui::CalcTextSize("<Task>").x * 0.5 - 10);
        ImGui::TextUnformatted("<Task>");
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - textWidth * 0.5 - 10);
        ImGui::TextUnformatted(m_node->getName().c_str());

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(size.x - ed::GetStyle().NodePadding.x - ed::GetStyle().NodePadding.z, 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Spacing();

        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            BaseDataLink * link = *it;
            auto data = link->internalData().get<GuiPinData>();

            if (data == NULL)
                data = link->internalData().get_or_create<GuiPinData,TaskPinGuiInput>(link);

            data->draw(fw);
        }

        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            BaseDataLink * link = *it;
            auto data = link->internalData().get<GuiPinData>();

            if (data == NULL)
                data = link->internalData().get_or_create<GuiPinData,TaskPinGuiOutput>(link);

            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + Size.x);
            data->draw(fw);
        }

        ImGui::Dummy(Size);
        ed::EndNode();

        ed::PopStyleColor();
        ImGui::PopStyleVar();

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
            auto data = link->internalData().get_or_create<GuiPinData,TaskPinGuiInput>(link);
            data->validateConnections(c);
        }

        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            BaseDataLink * link = *it;
            auto data = link->internalData().get_or_create<GuiPinData,TaskPinGuiInput>(link);
            data->validateConnections(c);
        }
    }

    void move(const Vector2 & p) {
        ed::SetNodePosition(getId(), ImVec2(p[0],p[1]));
    }

    void resize(const Vector2 & p) {
        Size=ImVec2(p[0],p[1]);
        ed::SetGroupSize(getId(), ImVec2(p[0],p[1]));
    }


private:
    flow::BaseNode * getNode() override { return m_node; }

    flow::TaskNode * m_node;
    ImColor Color;
    ImVec2 Size;
    bool m_show_temrinal;
};

}

