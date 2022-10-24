#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/model/Links.h>
#include <external_imgui-node-editor.h>
#include <ros2/flow/BaseObject.h>

namespace ros2::flow::visual {

class FlowView;

class GuiPinData : public flow::InternalDataContainer::InternalData {
public:

    GuiPinData()
    : m_ID(this) {}

    virtual ~GuiPinData() { }

    inline ed::PinId getId() const { return m_ID; }

    virtual bool canConnect(GuiPinData * p) = 0;

    virtual void connect(GuiPinData * p) = 0;

    virtual void disconnect(GuiPinData * p) = 0;

    virtual bool isConnected() = 0;

    virtual void draw(FlowView * fw) = 0;

    void DrawPinIcon(const std::type_info & type_info, int alpha = 255) {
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

        int type = type_info.hash_code();
        unsigned char R = (type & 0xff);
        unsigned char G = (type & 0xff00) >> 8;
        unsigned char B = (type & 0xff0000) >> 16;

        const int s_PinIconSize = 24;
        ImColor color(R, G, B);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, isConnected(), color, ImColor(32, 32, 32, alpha));
    }

    virtual void validateConnections(FlowView * c) = 0;

protected:
    ed::PinId m_ID;
};

class DataNodeLinkIn : public GuiPinData {
public:

    virtual ~DataNodeLinkIn() { }

    DataNodeLinkIn(flow::BaseDataNode * owner)
    : m_dataNode(owner) {}

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    bool isConnected() override;

    void draw(FlowView * fw) override;

    flow::BaseDataNode * getData() { return m_dataNode; }

    void validateConnections(FlowView * fw) override;

private:
    flow::BaseDataNode * m_dataNode;
};

class DataNodeLinkOut : public GuiPinData {
public:

    virtual ~DataNodeLinkOut() { }

    DataNodeLinkOut(flow::BaseDataNode * owner)
    : m_dataNode(owner) {}

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    bool isConnected() override;

    void draw(FlowView * fw) override;

    flow::BaseDataNode * getData() { return m_dataNode; }

    void validateConnections(FlowView * fw) override;

private:
    flow::BaseDataNode * m_dataNode;
};

class TaskPinGuiInput : public GuiPinData {
public:

    virtual ~TaskPinGuiInput() { }

    TaskPinGuiInput(flow::BaseDataLinkIn * link)
    : m_link(link) {}

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    bool isConnected() override;

    void draw(FlowView * fw) override;

    flow::BaseDataLink * getLink() { return m_link; }

    void validateConnections(FlowView * fw) override;

protected:
    flow::BaseDataLinkIn * m_link;
};


class TaskPinGuiOutput : public GuiPinData {
public:

    TaskPinGuiOutput(flow::BaseDataLinkOut * link)
    : m_link(link) {}

    virtual ~TaskPinGuiOutput() { }

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    bool isConnected() override;

    void draw(FlowView * fw) override;

    flow::BaseDataLink * getLink() { return m_link; }

    void validateConnections(FlowView * fw) override;

protected:
    flow::BaseDataLinkOut * m_link;
};



class DataPinGuiInput : public GuiPinData {
public:

    DataPinGuiInput(flow::BaseData * link)
    : m_data(link) {}

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    bool isConnected() override;

    void draw(FlowView * fw) override;

    void validateConnections(FlowView * fw) override;

protected:
    flow::BaseData * m_data;
};

class DataPinGuiOutput : public GuiPinData {
public:

    DataPinGuiOutput(flow::BaseData * link)
    : m_data(link) {}

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    bool isConnected() override;

    void draw(FlowView * fw) override;

    void validateConnections(FlowView * fw) override;

protected:
    flow::BaseData * m_data;
};

}

