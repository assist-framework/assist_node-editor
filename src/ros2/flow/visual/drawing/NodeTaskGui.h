#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <imgui_node_editor_internal.h>

namespace ros2::flow::visual {

class PinGui_in : public BaseNodeGui {
public:

    PinGui_in(flow::TaskNode * node)
    : m_node(node) {}

    virtual flow::BaseNode * getNode() { return m_node; }

    void draw(FlowView * fw) override {
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0);

        ed::BeginNode(m_ID);

        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            BaseDataLinkIn * link = *it;
            auto data_link = link->internalData().get_or_create<GuiPinData,TaskPinGuiInput>(link);

            data_link->draw(fw);
        }

        ed::EndNode();

        ImGui::PopStyleVar();
    }

    //nothing to do
    void validateConnections(FlowView * fw) override {
        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            BaseDataLinkIn * link = *it;
            auto data = link->internalData().get_or_create<GuiPinData,TaskPinGuiInput>(link);
            data->validateConnections(fw);
        }
    }

private:
    flow::TaskNode * m_node;
};


class PinGui_out : public BaseNodeGui {
public:

    PinGui_out(flow::TaskNode * node)
    : m_node(node) {}

    virtual flow::BaseNode * getNode() { return m_node; }

    void draw(FlowView * fw) override {
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0);

        ed::BeginNode(m_ID);

        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            BaseDataLinkOut * link = *it;
            auto data_link = link->internalData().get_or_create<GuiPinData,TaskPinGuiOutput>(link);
            data_link->draw(fw);
        }

        ed::EndNode();

        ImGui::PopStyleVar();
    }

    //nothing to do
    void validateConnections(FlowView * fw) {
        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            BaseDataLinkOut * link = *it;
            auto data = link->internalData().get_or_create<GuiPinData,TaskPinGuiOutput>(link);

            data->validateConnections(fw);
        }
    }

private:
    flow::TaskNode * m_node;
};

class NodeTaskGui : public BaseNodeGui {
public:

    NodeTaskGui(flow::TaskNode * node, ImColor color = ImColor(40, 40, 40))
    : m_node(node)
    , Color(color)
    , m_pins_in(node)
    , m_pins_out(node) {
        m_show_temrinal = false;
    }

    virtual ~NodeTaskGui() { }

    void draw(FlowView * fw) override {
        auto size = ed::GetNodeSize(getId());

        auto alpha = fw->getAlpha();
//        ed::PushStyleColor(ed::StyleColor_NodeBg, Color);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        auto sz_node = ed::GetNodeSize(getId());
        auto sz_pin_in = ed::GetNodeSize(m_pins_in.getId());
        auto sz_pin_out = ed::GetNodeSize(m_pins_out.getId());

        if (ed::IsNodeSelected(m_pins_in.getId())) {
            ed::SelectNode(getId(),true);
            ed::DeselectNode(m_pins_in.getId());
        }

        if (ed::IsNodeSelected(m_pins_out.getId())) {
            ed::SelectNode(getId(),true);
            ed::DeselectNode(m_pins_out.getId());
        }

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

        ImVec2 posHeader = ImGui::GetCursorPos();

        auto pos = ImGui::GetCursorPos();
        ImGui::Dummy(ImVec2(sz_pin_in.x + sz_pin_out.x, std::max(sz_pin_in.y,sz_pin_out.y)));
        ImGui::SetCursorPos(pos);

        auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNodeBuilder();
        builder.m_IsGroup = true;

        ImGui::Dummy(builder.m_CurrentNode->m_GroupBounds.GetSize());
        builder.m_GroupBounds = ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        builder.m_GroupBounds.Floor();

        ed::EndNode();

        ImGui::PopStyleVar();

        ed::SetNodePosition(m_pins_in.getId(),
                            posHeader);
        m_pins_in.draw(fw);

        ed::SetNodePosition(m_pins_out.getId(),
                            posHeader + ImVec2(sz_node.x - sz_pin_out.x - 5,0));

        m_pins_out.draw(fw);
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
        m_pins_in.validateConnections(fw);
        m_pins_out.validateConnections(fw);
    }


    void dragAction(FlowView * fw) override {
        auto data = m_node->internalData().get<graphics::GraphicsData>();
        auto pos = ed::GetNodePosition(getId());
        data->setPosition(pos.x,pos.y);
    }

    void resizeAction(FlowView * fw) override {
//        auto new_size = ed::GetNodeSize(getId());
////        ((ax::NodeEditor::Detail::EditorContext*)fw->m_Editor)->FindNode(getId())->m_GroupBounds.GetSize();


////        data->resize(size.x,size.y);
////        auto new_size = ((ax::NodeEditor::Detail::EditorContext*)fw->m_Editor)->FindNode(getId())->m_GroupBounds.GetSize();
////        auto new_size = ed::GetNodeSize(getId());
////        std::cout << "RESIZE " << new_size.x << " " << new_size.y << std::endl;
//        if (new_size.x != 0 && new_size.y!=0) {
//            auto data = m_node->internalData().get<graphics::GraphicsData>();
//            data->resize(new_size.x,new_size.y);

//            m_resizing = true;
//        }
    }

    void selectAction(FlowView * /*fw*/) override {}

private:
    flow::BaseNode * getNode() override { return m_node; }

    flow::TaskNode * m_node;
    ImColor Color;

    bool m_show_temrinal;

    PinGui_in m_pins_in;
    PinGui_out m_pins_out;
};

}

