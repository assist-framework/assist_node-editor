#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <imgui_node_editor_internal.h>
#include <ros2/flow/visual/drawing/DataNodeGui.h>

namespace ros2::flow::visual {

class Connection : public flow::InternalDataContainer::InternalData {
public:

    Connection(BaseDataLink * link)
    : m_link(link)
    , m_ID(this) {}

    virtual ~Connection() {
        std::cout << "DELETE" << std::endl;
    }

//    bool equal(const GuiPinData * in,const GuiPinData * out) {
//        return in == m_in && out == m_out;
//    }

//    const GuiPinData * getInput() { return m_in; }

//    const GuiPinData * getOutput() { return m_out; }

//    ed::LinkId getID() { return m_ID; }

//    ed::PinId getStartPinID() { return m_in->getId(); }

//    ed::PinId getEndPinID() { return m_out->getId(); }

//    bool isValid() { return m_valid; }

//    void invalidate() { m_valid = false; }

//    void validate() { m_valid = true; }

    void disconnect() {
        std::cout << "DISCONNECT" << std::endl;
//        m_in->disconnect(m_out);
        m_link->disconnect();
    }

    void draw(FlowView * /*fw*/) {
        if (m_link->getLinked() == NULL) return;

        DataNodeGui * node_gui = m_link->getLinked()->internalData().get<BaseNodeGui,DataNodeGui>();

        if (node_gui == NULL) return;

        GuiPinData * task_pin = m_link->internalData().get<GuiPinData>();
        ImColor color_link(255,255,255);

        if (m_link->isInput())
            ed::Link(m_ID,
                     task_pin->getId(),
                     node_gui->getOutputPin()->getId(),
                     color_link, 2.0f);
        else
            ed::Link(m_ID,
                     node_gui->getInputPin()->getId(),
                     task_pin->getId(),
                     color_link, 2.0f);
    }

private:
    BaseDataLink * m_link;
    ed::LinkId m_ID;
};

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


        auto pos = ImGui::GetCursorPos();

        float sz_in = 0;
        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            BaseDataLinkIn * link = *it;
            auto data_link = link->internalData().get_or_create<GuiPinData,TaskPinGuiInput>(link);

            float calc = ImGui::CalcTextSize(link->getName().c_str()).x;
            sz_in = std::max(sz_in,calc);

            data_link->draw(fw);
            ImGui::SameLine(0);
            ImGui::Text(link->getName().c_str());
        }

        ImGui::SetCursorPosY(pos.y);
        float sz_out = 0;
        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            BaseDataLinkOut * link = *it;
            auto data_link = link->internalData().get_or_create<GuiPinData,TaskPinGuiOutput>(link);

            float calc = ImGui::CalcTextSize(link->getName().c_str()).x;
            sz_out = std::max(sz_out,calc);
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x - calc - 50);

            ImGui::Text(link->getName().c_str());
            ImGui::SameLine(0);
            data_link->draw(fw);
        }

        ImGui::SetCursorPos(pos);
        ImGui::Dummy(ImVec2(sz_in+sz_out+100,1));

        ed::EndNode();

        ImGui::PopStyleVar();




        //draw connections
        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            BaseDataLink * link = (*it);
            Connection * tc = link->internalData().get_or_create<Connection>(link);
            tc->draw(fw);
        }

        //draw connections
        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            BaseDataLink * link = (*it);
            Connection * tc = link->internalData().get_or_create<Connection>(link);
            tc->draw(fw);
        }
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
    float m_right_column;
    bool m_show_temrinal;
};

}

