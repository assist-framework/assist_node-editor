#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <imgui_node_editor_internal.h>

namespace ros2::flow::visual {

class NodeTaskGui : public BaseNodeGui {
public:

    NodeTaskGui(flow::TaskNode * node)
    : m_node(node) {
        m_show_temrinal = false;
    }

    virtual ~NodeTaskGui() { }

    void draw(FlowView * fw) override {
        auto size = ed::GetNodeSize(getId());

        auto alpha = fw->getAlpha();
//        ed::PushStyleColor(ed::StyleColor_NodeBg, Color);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        auto data = m_node->internalData().get<graphics::GraphicsData>();
        ed::SetNodePosition(getId(),ImVec2(data->getPosition()[0],data->getPosition()[1]));

        ed::BeginNode(m_ID);

        auto textWidth = ImGui::CalcTextSize(m_node->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - ImGui::CalcTextSize("<Task>").x * 0.5 - 10);
        ImGui::TextUnformatted("<Task>");
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - textWidth * 0.5 - 10);
        ImGui::TextUnformatted(m_node->getName().c_str());

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(size.x - 15, 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Spacing();

//        ImGui::BeginChild("input", ImVec2(100, 100),ImGuiWindowFlags_NoMove|ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoScrollbar);
//        ImGui::BeginColumns("pins",2,ImGuiOldColumnFlags_GrowParentContentsSize|ImGuiOldColumnFlags_NoResize);



        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            BaseDataLinkIn * link = *it;
            auto data_link = link->internalData().get_or_create<GuiPinData,TaskPinGuiInput>(link);
            data_link->draw(fw);
        }
//        ImGui::EndChild();

//        ImGui::NextColumn();

//        ImGui::BeginChild("output", ImVec2(100, 100),ImGuiWindowFlags_NoMove|ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoScrollbar);
        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            BaseDataLinkOut * link = *it;
            auto data_link = link->internalData().get_or_create<GuiPinData,TaskPinGuiOutput>(link);
            data_link->draw(fw);
        }
//        ImGui::EndChild();

//        ImGui::EndColumns();
//        ImGui::EndChild();

        ed::EndNode();

        ImGui::PopStyleVar();
    }

    void show_terminal() {
        if (!ImGui::Begin("Terminal", &m_show_temrinal)) {
            ImGui::End();
            return;
        }

        ImGui::End();
    }

    //nothing to do
    void validateConnections(FlowView * fw) {
        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            BaseDataLinkIn * link = *it;
            auto data = link->internalData().get_or_create<GuiPinData,TaskPinGuiInput>(link);
            data->validateConnections(fw);
        }

        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            BaseDataLinkOut * link = *it;
            auto data = link->internalData().get_or_create<GuiPinData,TaskPinGuiOutput>(link);

            data->validateConnections(fw);
        }
    }


    void dragAction(FlowView * fw) override {
        auto data = m_node->internalData().get<graphics::GraphicsData>();
        auto pos = ed::GetNodePosition(getId());
        data->setPosition(pos.x,pos.y);
    }

    flow::BaseNode * getNode() override { return m_node; }

private:
    flow::TaskNode * m_node;

    bool m_show_temrinal;
};

}

