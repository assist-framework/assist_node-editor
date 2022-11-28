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



class DataNodeGui : public BaseNodeGui, public Connectable {
public:

    class ResizeArea : public BaseNodeGui {
    public:

        ResizeArea(DataNodeGui * node)
        : m_node(node){}

        virtual flow::BaseNode * getNode() { return m_node->m_data; }

        void draw(FlowView * fw) override {
            const float RESIZE_PADDING = fw->getResizePadding();

            ed::SetNodePosition(getId(), ed::GetNodePosition(m_node->getId())+ ImVec2(-RESIZE_PADDING,-RESIZE_PADDING));

            ed::PushStyleColor(ed::StyleColor_NodeBg, ImColor(0, 0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0);
            ed::BeginNode(m_ID);

            auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNodeBuilder();
            builder.m_IsGroup = true;

            double w = std::max(builder.m_CurrentNode->m_GroupBounds.GetSize().x,m_minimum_size.x + 20);
            double h = std::max(builder.m_CurrentNode->m_GroupBounds.GetSize().y,m_minimum_size.y );

            ImVec2 size_resize(w ,h);

            ImVec2 posHeader = ImGui::GetCursorPos();
            ImGui::Dummy(size_resize);
            builder.m_GroupBounds = ImRect(posHeader, posHeader + size_resize);
            builder.m_GroupBounds.Floor();

            ed::EndNode();
            ImGui::PopStyleVar();
            ed::PopStyleColor();

            m_size = ed::GetNodeSize(m_ID);
        }

        void setMinimumSize(const ImVec2 & s) {
            m_minimum_size = s;
        }

        ImVec2 getSize() {
            return m_size;
        }

        DataNodeGui * m_node;
        ImVec2 m_minimum_size;
        ImVec2 m_size;
    };

    DataNodeGui(flow::BaseDataNode * node, ImColor color = ImColor(100, 20, 20))
    : m_data(node)
//    , m_input(this)
//    , m_output(this)
    , m_resize(this)
    , Color(color) {}


    void draw(FlowView * fw) override {
        auto alpha = fw->getAlpha();
        ed::PushStyleColor(ed::StyleColor_NodeBg, Color);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);


        if (ed::IsNodeSelected(m_resize.getId())) {
            ed::SelectNode(getId(),true);
            ed::DeselectNode(m_resize.getId());
        }

        auto& editorStyle = ed::GetStyle();
        const ImVec4 & NODE_PADDING = editorStyle.NodePadding;

        const float RESIZE_PADDING = fw->getResizePadding();

        ed::BeginNode(m_ID);

        ImVec2 pos = ImGui::GetCursorPos();
//        ImGui::SetCursorPos(pos);

        std::string templateName = "<" + m_data->getTemplateName() + ">";
        double class_size = ImGui::CalcTextSize(m_data->getClassName().c_str()).x;
        double template_size = ImGui::CalcTextSize(templateName.c_str()).x;

        PinIn * pin_in = m_data->internalData().get_or_create<PinIn>(this);
        PinOut * pin_out = m_data->internalData().get_or_create<PinOut>(this);

        //pins
        pin_in->draw(fw);
        ImGui::SetCursorPos(ImVec2(pos.x + (m_resize.getSize().x - 40 - RESIZE_PADDING - NODE_PADDING.z),pos.y));
        pin_out->draw(fw);

        //text
        ImGui::SetCursorPos(ImVec2(pos.x + m_resize.getSize().x * 0.5 - class_size * 0.5 - RESIZE_PADDING,pos.y));
        ImGui::TextUnformatted(m_data->getClassName().c_str());
        if (! m_data->getTemplateName().empty()) {
            std::string templateName = "<" + m_data->getTemplateName() + ">";
            ImGui::SetCursorPos(ImVec2(pos.x + m_resize.getSize().x * 0.5 - template_size * 0.5 - RESIZE_PADDING,pos.y+15));
            ImGui::TextUnformatted(templateName.c_str());
        }

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(m_resize.getSize().x - 16 - RESIZE_PADDING - RESIZE_PADDING, 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Spacing();


        ImVec2 posHeader = ImGui::GetCursorPos();
        double header_height = posHeader.y - pos.y + RESIZE_PADDING + RESIZE_PADDING;


        double padding_width = std::max(class_size,template_size) + 80 - NODE_PADDING.x - NODE_PADDING.z;
        double padding_height = m_resize.getSize().y - (header_height + 16);

        m_resize.setMinimumSize(ImVec2(padding_width+RESIZE_PADDING+RESIZE_PADDING,header_height));
        ImGui::Dummy(ImVec2(m_resize.getSize().x-RESIZE_PADDING-RESIZE_PADDING- NODE_PADDING.x - NODE_PADDING.z,padding_height));

        if (padding_height > 0) {
            auto widget = m_data->internalData().get<WidgetData>();

            if (widget==NULL) {
                widget = WidgetFactory::getFactory()->create(m_data);
                m_data->internalData().set<WidgetData>(widget);
            }


            double widget_width = m_resize.getSize().x - 16 - RESIZE_PADDING - RESIZE_PADDING;
            double widget_height = padding_height;
            ImGui::GetWindowDrawList()->AddRectFilled(posHeader,posHeader + ImVec2(widget_width, widget_height),
                ImColor(250, 0, 50), ImGui::GetTextLineHeight() * 0.25f);

            ImGui::SetCursorPos(posHeader) ;
//            ImGui::BeginChild("widget",ImVec2(widget_width,widget_height),true);
            widget->draw(widget_width,widget_height);
//            ImGui::EndChild();
        }


        ed::EndNode();
        ImGui::PopStyleVar();
        ed::PopStyleColor();


        m_resize.draw(fw);

    }

    flow::BaseNode * getNode() override { return m_data; }

    flow::BaseDataNode * getDataNode() { return m_data; }

    void dragAction(FlowView * /*fw*/) override {
        auto data = m_data->internalData().get<graphics::GraphicsData>();
        auto pos = ed::GetNodePosition(getId());
        data->setPosition(pos.x,pos.y);
    }

    void resizeAction(FlowView * /*fw*/) override {}

    void selectAction(FlowView * /*fw*/) override {}

    bool canConnect(Connectable * c) override {
        if (dynamic_cast<DataLinkGui*>(c))
            return c->canConnect(this);
        return false;
    }

    void connect(Connectable * c) override {
        if (dynamic_cast<DataLinkGui*>(c))
            c->connect(this);
    }

    void disconnect() override {
        std::cerr << "Error disconnect is callaed on a data, this should be done on a Connection Pin" << std::endl;
    }

    const std::type_info & getTypeInfo() const { return m_data->getTypeInfo(); }

private:
    flow::BaseDataNode * m_data;
//    PinIn m_input;
//    PinOut m_output;
    ResizeArea m_resize;
    ImColor Color;
};

}

