#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/model/Links.h>
#include <external_imgui-node-editor.h>

namespace ros2::flow::visual {

class GuiPinData : public flow::InternalDataContainer::InternalData {
public:

    GuiPinData()
    : m_ID(this) {}

    virtual ~GuiPinData() { std::cout << "DELETE GuiPinData" << std::endl; }

    virtual bool canConnect(GuiPinData * p) = 0;

    virtual void connect(GuiPinData * p) = 0;

    virtual bool isConnected() = 0;

    virtual void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder,double w) = 0;

    void DrawPinIcon(int alpha) {
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;
//        ImColor  color = GetIconColor(pin.Type);
//        color.Value.w = alpha / 255.0f;
//        switch (pin.Type)
//        {
//            case PinType::Flow:     iconType = IconType::Flow;   break;
//            case PinType::Bool:     iconType = IconType::Circle; break;
//            case PinType::Int:      iconType = IconType::Circle; break;
//            case PinType::Float:    iconType = IconType::Circle; break;
//            case PinType::String:   iconType = IconType::Circle; break;
//            case PinType::Object:   iconType = IconType::Circle; break;
//            case PinType::Function: iconType = IconType::Circle; break;
//            case PinType::Delegate: iconType = IconType::Square; break;
//            default:
//                return;
//        }


//        bool connected = m_data->isConnected();
        static const int s_PinIconSize = 24;
        ImColor color(255, 0, 0);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, isConnected(), color, ImColor(32, 32, 32, alpha));
    }

protected:
    ed::PinId m_ID;
};

class Connection {
public:
    typedef std::shared_ptr<Connection> SPtr;

    Connection(const GuiPinData * in,const GuiPinData * out)
    : m_in(in)
    , m_out(out)
    , m_StartPinID(m_in)
    , m_EndPinID(m_out)
    , m_color(255, 255, 255)
    , m_ID(this) {}

    virtual ~Connection() { std::cout << "DELETE Connection" << std::endl; }

    bool equal(const GuiPinData * in,const GuiPinData * out) {
        return in == m_in && out == m_out;
    }

    const GuiPinData * getInput() { return m_in; }

    const GuiPinData * getOutput() { return m_out; }

    ed::LinkId getID() { return m_ID; }

    ed::PinId getStartPinID() { return m_StartPinID; }

    ed::PinId getEndPinID() { return m_EndPinID; }

    ImColor getColor() { return m_color; }

private:
    const GuiPinData * m_in;
    const GuiPinData * m_out;
    ed::LinkId m_ID;

    ed::PinId m_StartPinID;
    ed::PinId m_EndPinID;

    ImColor m_color;
};

class DataNodeLinkIn : public GuiPinData {
public:

    virtual ~DataNodeLinkIn() { std::cout << "DELETE DataNodeLinkIn" << std::endl; }

    DataNodeLinkIn(flow::BaseDataNode * owner)
    : m_dataNode(owner) {}

    bool canConnect(GuiPinData * p);

    void connect(GuiPinData * p) {}

    bool isConnected() { return false; }

    void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder,double w) override {
        auto alpha = ImGui::GetStyle().Alpha;

        ed::BeginPin(m_ID, ed::PinKind::Input);
//        ed::PinPivotAlignment(ImVec2(1.0f, 0.5f));
//        ed::PinPivotSize(ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        DrawPinIcon(255);

//        ImGui::PopStyleVar();
        ed::EndPin();
    }

    flow::BaseDataNode * getData() { return m_dataNode; }

private:
    flow::BaseDataNode * m_dataNode;
};

class DataNodeLinkOut : public GuiPinData {
public:

    virtual ~DataNodeLinkOut() { std::cout << "DELETE DataNodeLinkOut" << std::endl; }

    DataNodeLinkOut(flow::BaseDataNode * owner)
    : m_dataNode(owner) {}

    bool canConnect(GuiPinData * p);

    void connect(GuiPinData * p) {}

    bool isConnected() { return false; }

    void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder,double w) override {
        auto alpha = ImGui::GetStyle().Alpha;

        ed::BeginPin(m_ID, ed::PinKind::Output);
        ed::PinPivotAlignment(ImVec2(1.0f, 0.5f));
        ed::PinPivotSize(ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        DrawPinIcon(255);

        ImGui::PopStyleVar();
        ed::EndPin();
    }

    flow::BaseDataNode * getData() { return m_dataNode; }

private:
    flow::BaseDataNode * m_dataNode;
};

class TaskPinGuiInput : public GuiPinData {
public:

    virtual ~TaskPinGuiInput() { std::cout << "DELETE TaskPinGuiInput" << std::endl; }

    TaskPinGuiInput(flow::BaseDataLink * link)
    : m_link(link) {}

    bool canConnect(GuiPinData * p);

    void connect(GuiPinData * p) {}

    bool isConnected() { return false; }

    void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder,double w) override {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + w);

        auto alpha = ImGui::GetStyle().Alpha;

        builder.Output(m_ID);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        if (!m_link->getName().empty()) {
            ImGui::TextUnformatted(m_link->getName().c_str());
        }

        ImGui::SameLine(0);

        DrawPinIcon((int)(alpha * 255));

        ImGui::PopStyleVar();
        builder.EndOutput();
    }

    flow::BaseDataLink * getLink() { return m_link; }

protected:
    flow::BaseDataLink * m_link;
};


class TaskPinGuiOutput : public GuiPinData {
public:

    TaskPinGuiOutput(flow::BaseDataLink * link)
    : m_link(link) {}

    virtual ~TaskPinGuiOutput() { std::cout << "DELETE TaskPinGuiOutput" << std::endl; }

    bool canConnect(GuiPinData * p);

    void connect(GuiPinData * p) {}

    bool isConnected() { return false; }

    void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder,double w) override {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + w);

        auto alpha = ImGui::GetStyle().Alpha;

        builder.Output(m_ID);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        if (!m_link->getName().empty()) {
            ImGui::TextUnformatted(m_link->getName().c_str());
        }

        ImGui::SameLine(0);

        DrawPinIcon((int)(alpha * 255));

        ImGui::PopStyleVar();
        builder.EndOutput();
    }

    flow::BaseDataLink * getLink() { return m_link; }

protected:
    flow::BaseDataLink * m_link;
};


}

