#include <ros2/flow/visual/drawing/PinGui.h>
#include <ros2/flow/visual/drawing/DataNodeGui.h>

namespace ros2::flow::visual {

static void DrawPinIcon(const std::type_info & type_info, bool connected = false, int alpha = 255) {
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
    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));
}


bool DataNodeLinkIn::canConnect(GuiPinData * p) {
    TaskPinGuiOutput* out = dynamic_cast<TaskPinGuiOutput*>(p);
    if (out == NULL) return false;

    return out->getLink()->canConnect(m_dataNode);
}

bool DataNodeLinkOut::canConnect(GuiPinData * p) {
    TaskPinGuiInput* in = dynamic_cast<TaskPinGuiInput*>(p);
    TaskPinGuiInOutput_in* inInout;
    if (in==NULL)
    {
        inInout = dynamic_cast<TaskPinGuiInOutput_in*>(p);
        if(inInout == NULL) return false;
        return inInout->getLink()->canConnect(m_dataNode);
    }
    else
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


bool TaskPinGuiInOutput_in::canConnect(GuiPinData * p) {
	TaskPinGuiInOutput_out * in = dynamic_cast<TaskPinGuiInOutput_out*>(p);
    DataNodeLinkOut * dataOut ;//= dynamic_cast<DataNodeLinkOut*>(p);
	if (in == NULL)
    {
        dataOut = dynamic_cast<DataNodeLinkOut*>(p);
        if (dataOut == NULL) return false;
        return m_link->canConnect(dataOut->getData());
    }
    else
        return m_link->canConnect(in->getLink());

}

bool TaskPinGuiInOutput_out::canConnect(GuiPinData * p) {
    TaskPinGuiInOutput_in *out = dynamic_cast<TaskPinGuiInOutput_in *>(p);
    if (out == NULL) return false;

    return out->getLink()->canConnect(m_link);
}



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

void TaskPinGuiInOutput_in::connect(GuiPinData * p) {
    DataNodeLinkOut * out = dynamic_cast<DataNodeLinkOut*>(p);
    TaskPinGuiInOutput_out * out_inout;
    if (out == NULL)
    {
        out_inout = dynamic_cast<TaskPinGuiInOutput_out*>(p);
        if (out_inout == NULL) return;
        m_link->connect(out_inout->getLink());

    }
    else
        m_link->connect(out->getData());
}

void TaskPinGuiInOutput_out::connect(GuiPinData * p) {
    TaskPinGuiInOutput_in * in_inout =  dynamic_cast<TaskPinGuiInOutput_in*>(p);
    if (in_inout == NULL)
        return;

    p->connect(this);
//    m_link->connect(in_inout->getLink());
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

    m_link->disconnect();
}

void TaskPinGuiOutput::disconnect(GuiPinData * p) {
    TaskPinGuiInOutput_in * in = dynamic_cast<TaskPinGuiInOutput_in*>(p);
    if (in == NULL) return;

    m_link->disconnect();
}

void TaskPinGuiInOutput_in::disconnect(GuiPinData * p) {
    TaskPinGuiInOutput_out * in = dynamic_cast<TaskPinGuiInOutput_out*>(p);
    if (in == NULL) return;

    m_link->disconnect();
}

void TaskPinGuiInOutput_out::disconnect(GuiPinData * p) {
    TaskPinGuiInOutput_in * in = dynamic_cast<TaskPinGuiInOutput_in*>(p);
    DataNodeLinkOut * DataOut;
    if (in == NULL)
    {
        DataOut = dynamic_cast<DataNodeLinkOut*>(p);
        if (DataOut == NULL) return;

        m_link->disconnect();
    }

    m_link->disconnect();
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





void TaskPinGuiInOutput_in::draw(FlowView * /*fw*/) {
    ed::BeginPin(m_ID, ed::PinKind::Input);
    DrawPinIcon(m_link->getTypeInfo());
    ed::EndPin();
}

void TaskPinGuiInOutput_out::draw(FlowView * /*fw*/) {
    ed::BeginPin(m_ID, ed::PinKind::Output);
    DrawPinIcon(m_link->getTypeInfo());
    ed::EndPin();
}


}

