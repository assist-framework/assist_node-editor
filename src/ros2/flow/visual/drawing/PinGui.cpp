#include <ros2/flow/visual/drawing/PinGui.h>
#include <ros2/flow/visual/drawing/DataNodeGui.h>

namespace ros2::flow::visual {


bool DataNodeLinkIn::canConnect(GuiPinData * p) {
    TaskPinGuiOutput* out = dynamic_cast<TaskPinGuiOutput*>(p);
    if (out == NULL) return false;

    return out->getLink()->canConnect(m_dataNode);
}

bool DataNodeLinkOut::canConnect(GuiPinData * p) {
    TaskPinGuiInput* in = dynamic_cast<TaskPinGuiInput*>(p);
    if (in==NULL) return false;

    return in->getLink()->canConnect(m_dataNode);
}

bool TaskPinGuiInput::canConnect(GuiPinData * p) {
    DataNodeLinkOut * out = dynamic_cast<DataNodeLinkOut*>(p);
    if (out == NULL) return false;

    return m_link->canConnect(out->getData());
}

bool TaskPinGuiOutput::canConnect(GuiPinData * p) {
    DataNodeLinkIn * in = dynamic_cast<DataNodeLinkIn*>(p);
    if (in == NULL) return false;

    return m_link->canConnect(in->getData());
}









void DataNodeLinkIn::connect(GuiPinData * p) {
    TaskPinGuiOutput* out = dynamic_cast<TaskPinGuiOutput*>(p);
    if (out == NULL) return;

    return out->getLink()->connect(m_dataNode);
}

void DataNodeLinkOut::connect(GuiPinData * p) {
    TaskPinGuiInput* in = dynamic_cast<TaskPinGuiInput*>(p);
    if (in==NULL) return;

    return in->getLink()->connect(m_dataNode);
}

void TaskPinGuiInput::connect(GuiPinData * p) {
    DataNodeLinkOut * out = dynamic_cast<DataNodeLinkOut*>(p);
    if (out == NULL) return;

    return m_link->connect(out->getData());
}

void TaskPinGuiOutput::connect(GuiPinData * p) {
    DataNodeLinkIn * in = dynamic_cast<DataNodeLinkIn*>(p);
    if (in == NULL) return;

    return m_link->connect(in->getData());
}








void DataNodeLinkIn::disconnect(GuiPinData * p) {
//    TaskPinGuiOutput* out = dynamic_cast<TaskPinGuiOutput*>(p);
//    if (out == NULL) return;

//    return out->getLink()->connect(m_dataNode);
}

void DataNodeLinkOut::disconnect(GuiPinData * p) {
//    TaskPinGuiInput* in = dynamic_cast<TaskPinGuiInput*>(p);
//    if (in==NULL) return;

//    return in->getLink()->connect(m_dataNode);
}

void TaskPinGuiInput::disconnect(GuiPinData * p) {
//    DataNodeLinkOut * out = dynamic_cast<DataNodeLinkOut*>(p);
//    if (out == NULL) return;

//    return m_link->connect(out->getData());
}

void TaskPinGuiOutput::disconnect(GuiPinData * p) {
//    DataNodeLinkIn * in = dynamic_cast<DataNodeLinkIn*>(p);
//    if (in == NULL) return;

//    return m_link->connect(in->getData());
}





bool DataNodeLinkIn::isConnected() {
    return false;
}

bool DataNodeLinkOut::isConnected() {
    return false;
}

bool TaskPinGuiInput::isConnected() {
    return m_link->isConnected();
}

bool TaskPinGuiOutput::isConnected() {
    return m_link->isConnected();
}








void DataNodeLinkIn::validateConnections(ConnectionsList & /*c*/) {}

void DataNodeLinkOut::validateConnections(ConnectionsList & /*c*/) {}



void TaskPinGuiInput::validateConnections(ConnectionsList & c) {
    flow::BaseDataNode * dst = m_link->getLink();
    if (dst == NULL) return;

    auto data_dst = (DataNodeGui*) dst->internalData().get<BaseNodeGui>();
    if (data_dst == NULL) return;

    c.validate(this,data_dst->getOutputPin());
}

void TaskPinGuiOutput::validateConnections(ConnectionsList & c) {
    flow::BaseDataNode * dst = m_link->getLink();
    if (dst == NULL) return;

    auto data_dst = (DataNodeGui*) dst->internalData().get<BaseNodeGui>();
    if (data_dst == NULL) return;

    c.validate(this,data_dst->getInputPin());
}

}

