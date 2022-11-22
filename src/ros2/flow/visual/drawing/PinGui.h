#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/model/Links.h>
#include <external_imgui-node-editor.h>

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

    void draw(FlowView * fw);

    flow::BaseDataNode * getData() { return m_dataNode; }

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

    void draw(FlowView * fw);

    flow::BaseDataNode * getData() { return m_dataNode; }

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

    void draw(FlowView * fw);

    flow::BaseDataLink * getLink() { return m_link; }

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

    void draw(FlowView * fw);

    flow::BaseDataLink * getLink() { return m_link; }

protected:
    flow::BaseDataLinkOut * m_link;
};


class TaskPinGuiInOutput_in : public GuiPinData {
public:

    TaskPinGuiInOutput_in(flow::BaseDataLinkInOut * link)
    : m_link(link) {}

    virtual ~TaskPinGuiInOutput_in() { }

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    void draw(FlowView * fw);

    flow::BaseDataLinkInOut * getLink() { return m_link; }

protected:
    flow::BaseDataLinkInOut * m_link;
};

class TaskPinGuiInOutput_out : public GuiPinData {
public:

    TaskPinGuiInOutput_out(flow::BaseDataLinkInOut * link)
    : m_link(link) {}

    virtual ~TaskPinGuiInOutput_out() { }

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    void draw(FlowView * fw);

    flow::BaseDataLinkInOut * getLink() { return m_link; }

protected:
    flow::BaseDataLinkInOut * m_link;
};

}

