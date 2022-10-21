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








void DataNodeLinkIn::validateConnections(FlowView * /*c*/) {}

void DataNodeLinkOut::validateConnections(FlowView * /*fw*/) {}



void TaskPinGuiInput::validateConnections(FlowView * fw) {
    flow::BaseDataNode * dst = m_link->getLink();
    if (dst == NULL) return;

    auto data_dst = (DataNodeGui*) dst->internalData().get_or_create<BaseNodeGui,DataNodeLinkOut>(dst);
    if (data_dst == NULL) return;

    fw->validateConnection(this,data_dst->getOutputPin());
}

void TaskPinGuiOutput::validateConnections(FlowView * fw) {
    flow::BaseDataNode * dst = m_link->getLink();
    if (dst == NULL) return;

    auto data_dst = (DataNodeGui*) dst->internalData().get_or_create<BaseNodeGui,DataNodeLinkIn>(dst);
    if (data_dst == NULL) return;

    fw->validateConnection(this,data_dst->getInputPin());
}



void DataNodeLinkIn::draw(FlowView * fw) {
    auto alpha = fw->Alpha;

    ed::BeginPin(m_ID, ed::PinKind::Input);
//        ed::PinPivotAlignment(ImVec2(0.0f, 0.5f));
//        ed::PinPivotSize(ImVec2(10, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

    DrawPinIcon(m_dataNode->getTypeInfo());

    ImGui::PopStyleVar();
    ed::EndPin();
}


void DataNodeLinkOut::draw(FlowView * fw) {
    auto alpha = fw->Alpha;

    ed::BeginPin(m_ID, ed::PinKind::Output);
    ed::PinPivotAlignment(ImVec2(1.0f, 0.5f));
    ed::PinPivotSize(ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

    DrawPinIcon(m_dataNode->getTypeInfo());

    ImGui::PopStyleVar();
    ed::EndPin();
}

void TaskPinGuiInput::draw(FlowView * fw) {
    auto alpha = fw->Alpha;

    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

    if (!m_link->getName().empty()) {
        ImGui::TextUnformatted(m_link->getName().c_str());
    }
    ImGui::SameLine(0);

    ed::BeginPin(m_ID, ed::PinKind::Input);

    DrawPinIcon(m_link->getTypeInfo(), (int)(alpha * 255));

    ImGui::PopStyleVar();
    ed::EndPin();
}

void TaskPinGuiOutput::draw(FlowView * fw) {
    auto alpha = fw->Alpha;

    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

    if (!m_link->getName().empty()) {
        ImGui::TextUnformatted(m_link->getName().c_str());
    }

    ImGui::SameLine(0);

    ed::BeginPin(m_ID, ed::PinKind::Output);

    DrawPinIcon(m_link->getTypeInfo());

    ImGui::PopStyleVar();
    ed::EndPin();
}

}

