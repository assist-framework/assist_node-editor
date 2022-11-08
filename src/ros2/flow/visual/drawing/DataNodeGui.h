#pragma once

#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/DataNode.h>

#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/drawing/PinGui.h>
#include <ros2/flow/visual/WidgetFactory.h>
#include <imgui_node_editor_internal.h>

namespace ros2::flow::visual {

//    std::string getName() override { return m_data->getName(); }
#define PIN_PADDING 8

class DataNodeGui : public BaseNodeGui {
public:

    class ResizeArea : public BaseNodeGui {
    public:

        ResizeArea(DataNodeGui * node)
        : m_node(node){}

        virtual flow::BaseNode * getNode() { return m_node->m_data; }

        void draw(FlowView * fw) override {

            ed::SetNodePosition(getId(), ed::GetNodePosition(m_node->getId())+ ImVec2(-PIN_PADDING,-PIN_PADDING));


            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0);
            ed::BeginNode(m_ID);

            std::string templateName = "<" + m_node->m_data->getTemplateName() + ">";
            double class_size = ImGui::CalcTextSize(m_node->m_data->getClassName().c_str()).x;
            double template_size = ImGui::CalcTextSize(templateName.c_str()).x;

            double width = std::max(class_size,template_size);

            ImGui::Dummy(ImVec2(class_size+60,40));

            auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNodeBuilder();
            builder.m_IsGroup = true;

            ImVec2 posHeader = ImGui::GetCursorPos();

            if (builder.m_CurrentNode->m_GroupBounds.GetWidth()<width+60)
                builder.m_CurrentNode->m_GroupBounds.Max.x=builder.m_CurrentNode->m_GroupBounds.Min.x+width+60;

            ImGui::Dummy(builder.m_CurrentNode->m_GroupBounds.GetSize());
            builder.m_GroupBounds = ImRect(posHeader, posHeader + ImVec2(builder.m_CurrentNode->m_GroupBounds.GetSize().x,builder.m_CurrentNode->m_GroupBounds.GetSize().y));
            builder.m_GroupBounds.Floor();

            ed::EndNode();
            ImGui::PopStyleVar();
        }

        ImVec2 getSize() {
            return ed::GetNodeSize(m_ID);
        }

        DataNodeGui * m_node;
//        ImVec2 size;
    };

    DataNodeGui(flow::BaseDataNode * node, ImColor color = ImColor(100, 20, 20))
    : m_data(node)
    , m_input(node)
    , m_output(node)
    , m_resize(this)
    , Color(color) {}


    void draw(FlowView * fw) override {
        auto alpha = fw->getAlpha();
        ed::PushStyleColor(ed::StyleColor_NodeBg, Color);


//        if (ed::IsNodeSelected(m_resize.getId())) {
//            ed::SelectNode(getId(),true);
//            ed::DeselectNode(m_resize.getId());
//        }




        ed::BeginNode(m_ID);

        auto pos = ImGui::GetCursorPos();
//        ImGui::Dummy(m_resize.getSize());
        ImGui::SetCursorPos(pos);

        std::string templateName = "<" + m_data->getTemplateName() + ">";
        double class_size = ImGui::CalcTextSize(m_data->getClassName().c_str()).x;
        double template_size = ImGui::CalcTextSize(templateName.c_str()).x;

        double width = std::max(class_size,template_size);

        m_input.draw(fw);

        ImGui::SetCursorPos(ImVec2(pos.x + (m_resize.getSize().x - 40 - width/2.0)/2.0,pos.y));
        ImGui::TextUnformatted(m_data->getClassName().c_str());

        ImGui::SetCursorPos(ImVec2(pos.x + (m_resize.getSize().x - 40 - PIN_PADDING - PIN_PADDING),pos.y));
        m_output.draw(fw);

        if (! m_data->getTemplateName().empty()) {
            std::string templateName = "<" + m_data->getTemplateName() + ">";
            ImGui::SetCursorPos(ImVec2(pos.x + (m_resize.getSize().x - 40 - template_size/2.0)/2.0,pos.y+15));
            ImGui::TextUnformatted(templateName.c_str());
        }

//        ImGui::GetWindowDrawList()->AddRectFilled(
//            ImGui::GetCursorScreenPos(),
//            ImGui::GetCursorScreenPos() + ImVec2(m_resize.getSize().x, 0),
//            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Spacing();

//        ImVec2 posHeader = ImGui::GetCursorPos();

//        auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNodeBuilder();
//        builder.m_IsGroup = true;

//        ImGui::Dummy(builder.m_CurrentNode->m_GroupBounds.GetSize());
//        builder.m_GroupBounds = ImRect(posHeader, posHeader + ImVec2(std::max(size.x - 20, builder.m_CurrentNode->m_GroupBounds.GetSize().x),builder.m_CurrentNode->m_GroupBounds.GetSize().y));
//        builder.m_GroupBounds.Floor();

//        m_resize.size = builder.m_GroupBounds.GetSize() + ImVec2(-PIN_PADDING*2,-PIN_PADDING*2);


        //            const int HEADER_SIZE=35;

        //            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0);

        //            ed::BeginNode(m_ID);

        //            auto pos = ImGui::GetCursorPos();
        //            ImGui::Dummy(size+ImVec2(0,HEADER_SIZE));
        //            ImGui::SetCursorPos(pos);

        //            m_input.draw(fw);
        //            ImGui::SameLine();
        //            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x-60);
        //            m_output.draw(fw);

        //            ed::EndNode();

        //            ImGui::PopStyleVar();

        //            if (size.y>HEADER_SIZE) {
        //                ImGui::SetCursorPos(pos + ImVec2(size.x/2 , HEADER_SIZE/2.0 + size.y/2.0));

        //                auto widget = m_node->internalData().get<WidgetData>();

        //                if (widget==NULL) {
        //                    widget = WidgetFactory::getFactory()->create(m_node);
        //                    m_node->internalData().set<WidgetData>(widget);
        //                }

        //                widget->draw();
        //            }


        ed::EndNode();

        ed::PopStyleColor();

        m_resize.draw(fw);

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
    ResizeArea m_resize;
    ImColor Color;
};

}

