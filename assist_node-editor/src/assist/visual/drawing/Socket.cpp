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

bool SocketDataOut::canConnect(BaseSocket * p) { return false; }
void SocketDataOut::connect(BaseSocket * p) {}
void SocketDataOut::disconnect(BaseSocket * p) {}
void SocketDataOut::update_links() {}

bool SocketSignalOut::canConnect(BaseSocket * p) { return false; }
void SocketSignalOut::connect(BaseSocket * p) {}
void SocketSignalOut::disconnect(BaseSocket * p) {}
void SocketSignalOut::update_links() {}

bool SocketList::canConnect(BaseSocket * p) { return false; }
void SocketList::connect(BaseSocket * p) {}
void SocketList::disconnect(BaseSocket * p) {}
void SocketList::update_links() {}

bool SocketLinkInOut_In::canConnect(BaseSocket * p) {
    return helper::canConnectFrom<SocketDataNode_Out, SocketLinkInOut_Out, SocketDataOut>(m_owner, p);
}
void SocketLinkInOut_In::connect(BaseSocket * p) {
    helper::connectFrom<SocketDataNode_Out, SocketLinkInOut_Out, SocketDataOut>(m_owner, p);
}
void SocketLinkInOut_In::disconnect(BaseSocket * p) {
    helper::disconnectFrom<SocketDataNode_Out, SocketLinkInOut_Out, SocketDataOut>(m_owner, p);
}
void SocketLinkInOut_In::update_links() {
    if (m_owner->getLinked()) {
        auto pin_dst = m_owner->getLinked()->internalData().get<NodePinGui>();

        helper::updateLinkFrom<DataNodePin, DataLinkInOutPin, DataOutPin>(this, pin_dst);
    } else
        m_links.clear();
}

bool SocketLinkInOut_Out::canConnect(BaseSocket * p) { return false; }
void SocketLinkInOut_Out::connect(BaseSocket * p) {}
void SocketLinkInOut_Out::disconnect(BaseSocket * p) {}
void SocketLinkInOut_Out::update_links() {}

bool SocketDataNode_In::canConnect(BaseSocket * p) {
    return helper::canConnectFrom<SocketDataNode_Out, SocketLinkInOut_Out, SocketDataOut>(m_owner, p);
}
void SocketDataNode_In::connect(BaseSocket * p) {
    helper::connectFrom<SocketDataNode_Out, SocketLinkInOut_Out, SocketDataOut>(m_owner, p);
}
void SocketDataNode_In::disconnect(BaseSocket * p) {
    helper::disconnectFrom<SocketDataNode_Out, SocketLinkInOut_Out, SocketDataOut>(m_owner, p);
}
void SocketDataNode_In::update_links() {
#ifdef NOINPUT
    if (m_owner->hasInput()) {
        // only one input possible
        if(auto incoming_node = dynamic_cast<core::SignalContainer*>(*m_owner->getInputs().begin())) {
            auto pin_dst =  incoming_node->internalData().get<NodePinGui>();

            helper::updateLinkFrom<DataNodePin, DataLinkInOutPin, DataOutPin>(this, pin_dst);
        }
    } else {
        m_links.clear();
    }
#endif
}

bool SocketDataNode_Out::canConnect(BaseSocket * p) { return false; }
void SocketDataNode_Out::connect(BaseSocket * p) {}
void SocketDataNode_Out::disconnect(BaseSocket * p) {}
void SocketDataNode_Out::update_links() {}

bool SocketDataLinkIn::canConnect(BaseSocket * p) {
    return helper::canConnectFrom<SocketDataNode_Out, SocketLinkInOut_Out, SocketDataOut>(m_owner, p);
}
void SocketDataLinkIn::connect(BaseSocket * p) {
    helper::connectFrom<SocketDataNode_Out, SocketLinkInOut_Out, SocketDataOut>(m_owner, p);
}
void SocketDataLinkIn::disconnect(BaseSocket * p) {
    helper::disconnectFrom<SocketDataNode_Out, SocketLinkInOut_Out, SocketDataOut>(m_owner, p);
}
void SocketDataLinkIn::update_links() {
    if (m_owner->getLinked()) {
        auto pin_dst = m_owner->getLinked()->internalData().get<NodePinGui>();

        helper::updateLinkFrom<DataNodePin, DataLinkInOutPin, DataOutPin>(this, pin_dst);
    } else
        m_links.clear();
}

bool SocketDataLinkOut::canConnect(BaseSocket * p) {
    return helper::canConnectTo<SocketDataNode_In, SocketLinkInOut_In>(m_owner, p);
}
void SocketDataLinkOut::connect(BaseSocket * p) {
    helper::connectTo<SocketDataNode_In, SocketLinkInOut_In>(m_owner, p);
}
void SocketDataLinkOut::disconnect(BaseSocket * p) {
    helper::disconnectTo<SocketDataNode_In, SocketLinkInOut_In>(m_owner, p);
}
void SocketDataLinkOut::update_links() {
    if (m_owner->getLinked()) {
        auto pin_dst = m_owner->getLinked()->internalData().get<NodePinGui>();

        helper::updateLinkTo<DataNodePin, DataLinkInOutPin>(this, pin_dst);
    } else
        m_links.clear();
}

bool SocketTaskInSig::canConnect(BaseSocket * p) { return false; }
void SocketTaskInSig::connect(BaseSocket * p) {}
void SocketTaskInSig::disconnect(BaseSocket * p) {}
void SocketTaskInSig::update_links() {}

bool SocketGroup_In::canConnect(BaseSocket * p) { return false; }
void SocketGroup_In::connect(BaseSocket * p) {}
void SocketGroup_In::disconnect(BaseSocket * p) {}
void SocketGroup_In::update_links() {}

bool SocketGroup_Out::canConnect(BaseSocket * p) { return false; }
void SocketGroup_Out::connect(BaseSocket * p) {}
void SocketGroup_Out::disconnect(BaseSocket * p) {}
void SocketGroup_Out::update_links() {}

}

