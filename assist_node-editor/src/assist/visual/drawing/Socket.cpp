#include "assist/core/model/Base.h"
#include "assist/core/model/BaseData.h"
#include "assist/core/model/BaseLinks.h"
#include "assist/core/model/nodes/BaseNode.h"
#include "assist/visual/drawing/NodePinGui.h"
#include "SocketHelper.h"
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>

namespace assist::visual {

bool SocketData_In::canConnect(BaseSocket * p) { 
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        return m_owner->canAddInput(socket->getOwner());
    return false;
}
void SocketData_In::connect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->addInput(socket->getOwner());
}
void SocketData_In::disconnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->delInput(socket->getOwner());
}
void SocketData_In::update_links() {
    if (auto input = m_owner->getInput()) {
        auto pin_dst = input->internalData().get<NodePinGui>();

        helper::updateLinkFrom<DataNodePin, DataLinkInOutPin, DataOutPin>(this, pin_dst);
    } else
        m_links.clear();
}

bool SocketData_Out::canConnect(BaseSocket * p) { return false; }
void SocketData_Out::connect(BaseSocket * p) {}
void SocketData_Out::disconnect(BaseSocket * p) {}
void SocketData_Out::update_links() {}

bool SocketLink_In::canConnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        return m_owner->canConnect(socket->getOwner());
    return false;
}
void SocketLink_In::connect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->connect(socket->getOwner());
}
void SocketLink_In::disconnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->disconnect(socket->getOwner());
}
void SocketLink_In::update_links() {
    if (m_owner->isConnected()) {
        auto pin_dst = m_owner->getLinked()->internalData().get<NodePinGui>();

        helper::updateLinkFrom<DataNodePin, DataLinkInOutPin, DataOutPin>(this, pin_dst);
    } else
        m_links.clear();
}

bool SocketLink_Out::canConnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_In*>(p))
        return m_owner->canConnect(socket->getOwner());
    else if(auto * socket = dynamic_cast<SocketLinkInOut_In*>(p))
        return m_owner->canConnect(socket->getOwner());
    return false;
}
void SocketLink_Out::connect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_In*>(p))
        m_owner->connect(socket->getOwner());
    if(auto * socket = dynamic_cast<SocketLinkInOut_In*>(p))
        m_owner->connect(socket->getOwner());
}
void SocketLink_Out::disconnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_In*>(p))
        m_owner->disconnect(socket->getOwner());
    if(auto * socket = dynamic_cast<SocketLinkInOut_In*>(p))
        m_owner->disconnect(socket->getOwner());
}
void SocketLink_Out::update_links() {
    if (m_owner->getLinked()) {
        auto pin_dst = m_owner->getLinked()->internalData().get<NodePinGui>();

        helper::updateLinkTo<DataNodePin, DataLinkInOutPin>(this, pin_dst);
    } else
        m_links.clear();
}

bool SocketLinkInOut_In::canConnect(BaseSocket * p) { 
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        return m_owner->canConnect(socket->getOwner());
    return false;
}
void SocketLinkInOut_In::connect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->connect(socket->getOwner());
}
void SocketLinkInOut_In::disconnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->disconnect(socket->getOwner());
}
void SocketLinkInOut_In::update_links() {
    if (m_owner->getLinked()) {
        auto pin_dst = m_owner->getLinked()->internalData().get<NodePinGui>();

        helper::updateLinkFrom<DataNodePin, DataLinkInOutPin, DataOutPin>(this, pin_dst);
    } else
        m_links.clear();
}


bool SocketSignal_In::canConnect(BaseSocket * p) { return false; }
void SocketSignal_In::connect(BaseSocket * p) {}
void SocketSignal_In::disconnect(BaseSocket * p) {}
void SocketSignal_In::update_links() {}

bool SocketSignal_Out::canConnect(BaseSocket * p) { return false; }
void SocketSignal_Out::connect(BaseSocket * p) {}
void SocketSignal_Out::disconnect(BaseSocket * p) {}
void SocketSignal_Out::update_links() {}

bool SocketList::canConnect(BaseSocket * p) { return false; }
void SocketList::connect(BaseSocket * p) {}
void SocketList::disconnect(BaseSocket * p) {}
void SocketList::update_links() {}

bool SocketGroup_In::canConnect(BaseSocket * p) { return false; }
void SocketGroup_In::connect(BaseSocket * p) {}
void SocketGroup_In::disconnect(BaseSocket * p) {}
void SocketGroup_In::update_links() {}

bool SocketGroup_Out::canConnect(BaseSocket * p) { return false; }
void SocketGroup_Out::connect(BaseSocket * p) {}
void SocketGroup_Out::disconnect(BaseSocket * p) {}
void SocketGroup_Out::update_links() {}

}

