#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <imgui_node_editor_internal.h>
#include <ros2/flow/visual/drawing/DataNodeGui.h>

namespace ros2::flow::visual {

class BaseConnection : public flow::InternalDataContainer::InternalData {
public:

        BaseConnection(BaseDataLink * link)
    : m_link(link)
    , m_ID(this) {}

    virtual ~BaseConnection() {
        std::cout << "DELETE" << std::endl;
    }

    void disconnect() {
        std::cout << "DISCONNECT" << std::endl;
//        m_in->disconnect(m_out);
        m_link->disconnect();
    }

    virtual void draw(FlowView * /*fw*/) {
        if (m_link->getLinked() == NULL) return;

        DataNodeGui * node_gui = m_link->getLinked()->internalData().get<BaseNodeGui,DataNodeGui>();

        if (node_gui == NULL) return;

        GuiPinData * task_pin = m_link->internalData().get<GuiPinData>();
        ImColor color_link(255,255,255);

        internalDraw(task_pin->getId(),
                     node_gui->getOutputPin()->getId(),
                     color_link);
    }

protected:
    virtual void internalDraw(ed::PinId pin1,ed::PinId pin2,const ImColor & color_link) = 0;

    BaseDataLink * m_link;
    ed::LinkId m_ID;
};

class InputConnection : public BaseConnection {
public:
    InputConnection(BaseDataLink * link)
    : BaseConnection(link) {}

    void internalDraw(ed::PinId pin1,ed::PinId pin2,const ImColor & color_link) override {
        ed::Link(m_ID,pin1,pin2,color_link, 2.0f);
    }
};

class OutputConnection : public BaseConnection {
public:
    OutputConnection(BaseDataLink * link)
    : BaseConnection(link) {}

    void internalDraw(ed::PinId pin1,ed::PinId pin2,const ImColor & color_link) override {
        ed::Link(m_ID,pin2,pin1,color_link, 2.0f);
    }
};

class InOutConnection : public BaseConnection {
public:
    InOutConnection(BaseDataLink * link)
    : BaseConnection(link) {}

    void internalDraw(ed::PinId pin1,ed::PinId pin2,const ImColor & color_link) override {
        ed::Link(m_ID,pin1,pin2,color_link, 2.0f);
    }

    virtual void draw(FlowView * /*fw*/) override {
        if (m_link->getLinked() == NULL) return;
        GuiPinData * task_pin = m_link->internalData().get<TaskPinGuiInOutput_in>();
        ImColor color_link(255,255,255);

        if (dynamic_cast<BaseDataLink*>(m_link->getLinked())) //If it is a link
        {
            GuiPinData * node_gui = m_link->getLinked()->internalData().get<TaskPinGuiInOutput_out>();

            if (node_gui == NULL) return;

            internalDraw(task_pin->getId(),
                         node_gui->getId(),
                         color_link);
        }
        else
        {
            DataNodeGui * node_gui = m_link->getLinked()->internalData().get<BaseNodeGui,DataNodeGui>();

            if (node_gui == NULL) return;

            internalDraw(task_pin->getId(),
                         node_gui->getOutputPin()->getId(),
                         color_link);
        }
    }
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

        float sz_inout = 0;

        for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
            BaseDataLinkInOut * link = *it;
            TaskPinGuiInOutput_in * data_link_in = link->internalData().get_or_create<TaskPinGuiInOutput_in>(link);
            TaskPinGuiInOutput_out * data_link_out = link->internalData().get_or_create<TaskPinGuiInOutput_out>(link);

            float calc = ImGui::CalcTextSize(link->getName().c_str()).x;
            sz_inout = std::max(calc,sz_inout);
            data_link_in->draw(fw);
            ImGui::SameLine(0);
            ImGui::Text(link->getName().c_str());
            ImGui::SameLine(0);
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x - calc - 80);
            data_link_out->draw(fw);
        }


        auto pos = ImGui::GetCursorPos();

        float sz_in = 0;
        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            BaseDataLinkIn * link = *it;
            auto data_link = link->internalData().get_or_create<TaskPinGuiInput>(link);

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
            auto data_link = link->internalData().get_or_create<TaskPinGuiOutput>(link);

            float calc = ImGui::CalcTextSize(link->getName().c_str()).x;
            sz_out = std::max(sz_out,calc);
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x - calc - 50);

            ImGui::Text(link->getName().c_str());
            ImGui::SameLine(0);
            data_link->draw(fw);
        }

        ImGui::SetCursorPos(pos);
        ImGui::Dummy(ImVec2(std::max(sz_in+sz_out+100,sz_inout+70),1));

        ed::EndNode();

        ImGui::PopStyleVar();




        //draw connections
        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
            BaseDataLink * link = (*it);
            BaseConnection * tc = link->internalData().get_or_create<BaseConnection,InputConnection>(link);
            tc->draw(fw);
        }

        //draw connections
        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
            BaseDataLink * link = (*it);
            BaseConnection * tc = link->internalData().get_or_create<BaseConnection,OutputConnection>(link);
            tc->draw(fw);
        }
        //draw connections
        for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
            BaseDataLink * link = (*it);
            BaseConnection * tc = link->internalData().get_or_create<BaseConnection,InOutConnection>(link);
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

