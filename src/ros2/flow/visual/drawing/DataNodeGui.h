#pragma once

#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/DataNode.h>

#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/drawing/PinGui.h>
#include <ros2/flow/visual/WidgetFactory.h>
#include <imgui_node_editor_internal.h>

namespace ros2::flow::visual {


class DataNodeGui : public BaseNodeGui {
public:

    class WidgetNode : public BaseNodeGui {
    public:

        WidgetNode(flow::BaseDataNode * node)
        : m_node(node)
        , m_input(node)
        , m_output(node){}

        virtual flow::BaseNode * getNode() { return m_node; }

        void draw(FlowView * fw) override {
            const int HEADER_SIZE=35;

            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0);

            ed::BeginNode(m_ID);

            auto pos = ImGui::GetCursorPos();
            ImGui::Dummy(size+ImVec2(0,HEADER_SIZE));
            ImGui::SetCursorPos(pos);

            m_input.draw(fw);
            ImGui::SameLine();
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x-60);
            m_output.draw(fw);

            ed::EndNode();

            ImGui::PopStyleVar();

            if (size.y>HEADER_SIZE) {
                ImGui::SetCursorPos(pos + ImVec2(size.x/2 , HEADER_SIZE/2.0 + size.y/2.0));

                auto widget = m_node->internalData().get<WidgetData>();

                if (widget==NULL) {
                    widget = WidgetFactory::getFactory()->create(m_node);
                    m_node->internalData().set<WidgetData>(widget);
                }

                widget->draw();
            }

        }

        void validateConnections(FlowView * fw) {
            m_input.validateConnections(fw);
            m_output.validateConnections(fw);
        }


        flow::BaseDataNode * m_node;
        DataNodeLinkIn m_input;
        DataNodeLinkOut m_output;
        ImVec2 size;
    };

    DataNodeGui(flow::BaseDataNode * node, ImColor color = ImColor(100, 20, 20))
    : m_data(node)

    , m_widget(node)
    , Color(color) {}

//    std::string getName() override { return m_data->getName(); }
#define PIN_PADDING 4

    void draw(FlowView * fw) override {
        auto size = ed::GetNodeSize(m_ID);

        auto alpha = fw->getAlpha();
        ed::PushStyleColor(ed::StyleColor_NodeBg, Color);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        ed::SetNodePosition(getId(), ed::GetNodePosition(m_widget.getId()) + ImVec2(-PIN_PADDING,-PIN_PADDING));

        if (ed::IsNodeSelected(m_widget.getId())) {
            ed::SelectNode(getId(),true);
            ed::DeselectNode(m_widget.getId());
        }

        m_widget.draw(fw);

        ed::BeginNode(m_ID);

        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - ImGui::CalcTextSize(m_data->getClassName().c_str()).x * 0.5 - 10);
        ImGui::TextUnformatted(m_data->getClassName().c_str());

        if (! m_data->getTemplateName().empty()) {
            std::string templateName = "<" + m_data->getTemplateName() + ">";
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - ImGui::CalcTextSize(templateName.c_str()).x * 0.5 - 10);
            ImGui::TextUnformatted(templateName.c_str());
        }

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(size.x - ed::GetStyle().NodePadding.x - ed::GetStyle().NodePadding.z, 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Spacing();

        ImVec2 posHeader = ImGui::GetCursorPos();

        auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNodeBuilder();
        builder.m_IsGroup = true;

        ImGui::Dummy(builder.m_CurrentNode->m_GroupBounds.GetSize());
        builder.m_GroupBounds = ImRect(posHeader, posHeader + ImVec2(std::max(size.x - 20, builder.m_CurrentNode->m_GroupBounds.GetSize().x),builder.m_CurrentNode->m_GroupBounds.GetSize().y));
        builder.m_GroupBounds.Floor();

        m_widget.size = builder.m_GroupBounds.GetSize() + ImVec2(-PIN_PADDING*2,-PIN_PADDING*2);

        ed::EndNode();

        ed::PopStyleColor();
        ImGui::PopStyleVar();


    }

    flow::BaseNode * getNode() override { return m_data; }

    void validateConnections(FlowView * fw) {
        m_widget.validateConnections(fw);
    }

    GuiPinData * getInputPin() { return &m_widget.m_input; }

    GuiPinData * getOutputPin() { return &m_widget.m_output; }

    void dragAction(FlowView * /*fw*/) override {
        auto data = m_data->internalData().get<graphics::GraphicsData>();
        auto pos = ed::GetNodePosition(getId());
        data->setPosition(pos.x,pos.y);
    }

    void resizeAction(FlowView * /*fw*/) override {}

    void selectAction(FlowView * /*fw*/) override {}

private:
    flow::BaseDataNode * m_data;
    WidgetNode m_widget;
    ImColor Color;
};

}

