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


bool DataPinGuiInput::canConnect(GuiPinData * p) {
    DataPinGuiOutput * out = dynamic_cast<DataPinGuiOutput*>(p);
    if (out == NULL) return false;

    return false;
}

bool DataPinGuiOutput::canConnect(GuiPinData * p) { return false; }


void DataPinGuiInput::connect(GuiPinData * p) { ; }

void DataPinGuiOutput::connect(GuiPinData * p) { ; }

void DataPinGuiInput::disconnect(GuiPinData * p) { ; }

void DataPinGuiOutput::disconnect(GuiPinData * p) { ; }


bool DataPinGuiInput::isConnected() { return false; }

bool DataPinGuiOutput::isConnected() { return false; }




void DataPinGuiInput::validateConnections(FlowView * fw) {
    ;
}

void DataPinGuiOutput::validateConnections(FlowView * fw) { ; }








void DataNodeLinkIn::connect(GuiPinData * p) {
    p->connect(this);
}

void DataNodeLinkOut::connect(GuiPinData * p) {
    p->connect(this);
}

void TaskPinGuiInput::connect(GuiPinData * p) {
    DataNodeLinkOut * out = dynamic_cast<DataNodeLinkOut*>(p);
    if (out == NULL) return;

    m_link->connect(out->getData());
}

void TaskPinGuiOutput::connect(GuiPinData * p) {
    DataNodeLinkIn * in = dynamic_cast<DataNodeLinkIn*>(p);
    if (in == NULL) return;

    m_link->connect(in->getData());
}





void DataNodeLinkIn::disconnect(GuiPinData * p) {
    p->disconnect(this);
}

void DataNodeLinkOut::disconnect(GuiPinData * p) {
    p->disconnect(this);
}

void TaskPinGuiInput::disconnect(GuiPinData * p) {
    DataNodeLinkOut * out = dynamic_cast<DataNodeLinkOut*>(p);
    if (out == NULL) return;

    m_link->disconnect(out->getData());
}

void TaskPinGuiOutput::disconnect(GuiPinData * p) {
    DataNodeLinkIn * in = dynamic_cast<DataNodeLinkIn*>(p);
    if (in == NULL) return;

    m_link->disconnect(in->getData());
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








void DataNodeLinkIn::validateConnections(FlowView * /*c*/) {}

void DataNodeLinkOut::validateConnections(FlowView * /*fw*/) {}



void TaskPinGuiInput::validateConnections(FlowView * fw) {
    flow::BaseDataNode * dst = m_link->getLink();
    if (dst == NULL) return;

    auto it = fw->getComponents().find(dst);
    if (it == fw->getComponents().cend()) return;

    DataNodeGui* data_dst = reinterpret_cast<DataNodeGui*>(it->second.get());

    fw->validateConnection(this,data_dst->getOutputPin());
}

void TaskPinGuiOutput::validateConnections(FlowView * fw) {
    for (auto it = m_link->getLinks().cbegin();it!=m_link->getLinks().cend();it++) {
        flow::BaseDataNode * dst = *it;
        if (dst == NULL) return;

        auto it_node = fw->getComponents().find(dst);
        if (it_node == fw->getComponents().cend()) continue;

        DataNodeGui* data_dst = reinterpret_cast<DataNodeGui*>(it_node->second.get());

        fw->validateConnection(this,data_dst->getInputPin());
    }
}



void DataNodeLinkIn::draw(FlowView * /*fw*/) {
    ed::BeginPin(m_ID, ed::PinKind::Input);
    DrawPinIcon(m_dataNode->getTypeInfo());
    ed::EndPin();
}


void DataNodeLinkOut::draw(FlowView * /*fw*/) {
    ed::BeginPin(m_ID, ed::PinKind::Output);
    DrawPinIcon(m_dataNode->getTypeInfo());
    ed::EndPin();
}

void TaskPinGuiInput::draw(FlowView * /*fw*/) {
    ed::BeginPin(m_ID, ed::PinKind::Input);
    DrawPinIcon(m_link->getTypeInfo());
    ed::EndPin();
}

void TaskPinGuiOutput::draw(FlowView * /*fw*/) {
    ed::BeginPin(m_ID, ed::PinKind::Output);
    DrawPinIcon(m_link->getTypeInfo());
    ed::EndPin();
}


void DataPinGuiInput::draw(FlowView * /*fw*/) {
    ed::BeginPin(m_ID, ed::PinKind::Output);
    DrawPinIcon(m_data->getTypeInfo());
    ed::EndPin();
}

void DataPinGuiOutput::draw(FlowView * /*fw*/) {
    ed::BeginPin(m_ID, ed::PinKind::Output);
    DrawPinIcon(m_data->getTypeInfo());
    ed::EndPin();
}

}

