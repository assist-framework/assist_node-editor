#pragma once

#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/DataNode.h>

#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/drawing/PinGui.h>
#include <ros2/flow/visual/WidgetFactory.h>

namespace ros2::flow::visual {

class DataNodeGui : public BaseNodeGui {
public:
    DataNodeGui(flow::BaseDataNode * node, ImColor color = ImColor(100, 20, 20))
    : m_data(node)
    , m_input(node)
    , m_output(node)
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

        auto widget = m_data->internalData().get<WidgetData>();

        if (widget==NULL) {
            widget = WidgetFactory::getFactory()->create(m_data);
            m_data->internalData().set<WidgetData>(widget);
        }


        widget->draw();

        ed::EndNode();

        ed::PopStyleColor();
        ImGui::PopStyleVar();
    }

    void move(const Vector2 & p) {
        ed::SetNodePosition(getId(), ImVec2(p[0],p[1]));
    }

    void resize(const Vector2 & p) {
        ed::SetGroupSize(getId(), ImVec2(p[0],p[1]));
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

    ImColor Color;
    ImVec2 Size;
};

}

