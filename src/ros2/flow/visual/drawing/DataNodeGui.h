#pragma once

#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/DataNode.h>

#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/drawing/PinGui.h>
#include <ros2/flow/visual/WidgetFactory.h>
#include <imgui_node_editor_internal.h>

namespace ros2::flow::visual {

class WidgetNode : public BaseNodeGui {
public:

    WidgetNode(flow::BaseDataNode * node)
    : m_node(node) {}

    virtual flow::BaseNode * getNode() { return m_node; }

    void draw(FlowView * fw) override {
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0);

        ed::BeginNode(m_ID);

        auto widget = m_node->internalData().get<WidgetData>();

        if (widget==NULL) {
            widget = WidgetFactory::getFactory()->create(m_node);
            m_node->internalData().set<WidgetData>(widget);
        }

        widget->draw();

        ed::EndNode();

        ImGui::PopStyleVar();
    }

private:
    flow::BaseDataNode * m_node;
};

class DataNodeGui : public BaseNodeGui {
public:
    DataNodeGui(flow::BaseDataNode * node, ImColor color = ImColor(100, 20, 20))
    : m_data(node)
    , m_input(node)
    , m_output(node)
    , m_widget(node)
    , Color(color) {}

//    std::string getName() override { return m_data->getName(); }

    void draw(FlowView * fw) override {
        auto size = ed::GetNodeSize(m_ID);

        auto alpha = fw->Alpha;
        ed::PushStyleColor(ed::StyleColor_NodeBg, Color);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        ed::BeginNode(m_ID);

        m_input.draw(fw);

        ImGui::SameLine();

        std::string className = m_data->getClassName();
        if (! m_data->getTemplateName().empty()) className += "\n<" + m_data->getTemplateName() + ">";
        className+="\n" + m_data->getName();

        ImGui::TextUnformatted(className.c_str());

        ImGui::SameLine();

        m_output.draw(fw);

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(size.x - ed::GetStyle().NodePadding.x - ed::GetStyle().NodePadding.z, 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Spacing();

        ImVec2 posHeader = ImGui::GetCursorPos();

//        auto pos = ImGui::GetCursorPos();
//        ImGui::Dummy(m_widget);
//        ImGui::SetCursorPos(pos);

        auto & builder = ((ax::NodeEditor::Detail::EditorContext*)fw->m_Editor)->GetNodeBuilder();
        builder.m_IsGroup = true;

        ImGui::Dummy(builder.m_CurrentNode->m_GroupBounds.GetSize());
        builder.m_GroupBounds = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        builder.m_GroupBounds.Floor();

        ed::EndNode();

        ed::PopStyleColor();
        ImGui::PopStyleVar();

        m_widget.draw(fw);
    }

    flow::BaseNode * getNode() override { return m_data; }

    void validateConnections(FlowView * fw) {
        m_input.validateConnections(fw);
        m_output.validateConnections(fw);
    }

    GuiPinData * getInputPin() { return &m_input; }

    GuiPinData * getOutputPin() { return &m_output; }

    void dragAction(FlowView * /*fw*/) override {
        auto data = m_data->internalData().get<graphics::GraphicsData>();
        auto pos = ed::GetNodePosition(getId());
        data->setPosition(pos.x,pos.y);
    }

    void resizeAction(FlowView * /*fw*/) override {}

    void selectAction(FlowView * /*fw*/) override {}

private:
    flow::BaseDataNode * m_data;
    DataNodeLinkIn m_input;
    DataNodeLinkOut m_output;
    WidgetNode m_widget;

    ImColor Color;
    ImVec2 Size;
};

}

