#include "assist/core/helper/Cast.h"
#include "assist/core/model/Base.h"
#include "assist/core/model/BaseData.h"
#include "assist/core/model/BaseLinks.h"
#include "assist/core/model/tasks/TaskInputs.h"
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

bool SocketData_Out::canConnect(BaseSocket * /*p*/ ) { return false; }
void SocketData_Out::connect(BaseSocket * /*p*/ ) {}
void SocketData_Out::disconnect(BaseSocket * /*p*/ ) {}
void SocketData_Out::update_links() {
    for(core::BaseSignal* sig : m_owner->getSignals()) {
        std::vector<core::BaseLocalTask *> tasks;
        sig->getInstalledInputsTasks(tasks);

        for(core::BaseLocalTask* task : tasks) {
            auto pin_dst = task->internalData().get<NodePinGui>().get();
            if(auto * pin = dynamic_cast<DataTaskPinGui*>(pin_dst)) {
                auto task_sockets = pin->getInSocket();
                for(SocketSignal_In* socket : task_sockets) {
                    socket->getOwner();
                    
                    m_links.push_back(LinkGui::SPtr(new LinkGui(socket, this)));
                }
            }
        }
    }
}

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

        helper::updateLinkFrom<BaseDataNodePin>(this, pin_dst);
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

bool SocketOnAnySignal::canConnect(BaseSocket * p) { 
    if(auto * socket = dynamic_cast<SocketData_Out*>(p)) {
        auto* in_sig = dynamic_cast<core::TaskInput_OnAnySignal*>(m_owner);

        for(auto * out_sig : socket->getOwner()->getSignals())
            if(in_sig->canConnect(out_sig))
                return true;
    }
    
    return false;
}
void SocketOnAnySignal::connect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p)) {
        auto* in_sig = dynamic_cast<core::TaskInput_OnAnySignal*>(m_owner);

        for(auto * out_sig : socket->getOwner()->getSignals())
            if(in_sig->canConnect(out_sig))
                in_sig->connect(out_sig);
    }
}
void SocketOnAnySignal::disconnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p)) {
        auto* in_sig = dynamic_cast<core::TaskInput_OnAnySignal*>(m_owner);

        for(auto * out_sig : socket->getOwner()->getSignals()) 
            in_sig->disconnect(out_sig);
    }
}
void SocketOnAnySignal::update_links() {}

static int signalOnAnySignal = RegisterSignalSocket().add_socket<SocketOnAnySignal, core::TaskInput_OnAnySignal>();

bool SocketSignal_Out::canConnect(BaseSocket * p) { return false; }
void SocketSignal_Out::connect(BaseSocket * p) {}
void SocketSignal_Out::disconnect(BaseSocket * p) {}
void SocketSignal_Out::update_links() {}

bool SocketList::canConnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        return m_owner->canConnect(socket->getOwner());
    return false;
}
void SocketList::connect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->connect(socket->getOwner());
}
void SocketList::disconnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->disconnect(socket->getOwner());
}

void SocketList::update_links() {
    auto incoming_links = m_owner->getLinked();
    if(incoming_links.empty()) {
        m_links.clear();
        return;
    }
    std::vector<bool> handled_links(incoming_links.size(), false); // to avoid a second loop when adding unregistered links

    auto registered_link = m_links.begin();
    while(registered_link != m_links.end()) { // while loop on iterator to allow O(1) deletion if no match found
        bool found = false;
        for(size_t i = 0 ; i < incoming_links.size(); ++i) {
            if(handled_links[i]) continue;

            auto pin_src = incoming_links[i]->internalData().get<NodePinGui>();
            auto socket = helper::get_socket_from<DataNodePin, DataLinkInOutPin, DataOutPin>(pin_src);
            if(!socket) continue;

            if(socket == registered_link->get()->getOutputSocket()) {
                found = true;
                handled_links[i] = true;
                break;
            }
        }
        if(!found) {
            (*registered_link) = m_links.back(); // O(1) deletion since order is not important
            m_links.pop_back();                  //
        } else
            ++registered_link;
    }

    if(m_links.size() != incoming_links.size()) { // some links have to be added
        for(size_t i = 0; i < handled_links.size(); ++i) {
            if(handled_links[i]) continue;

            auto pin_src = incoming_links[i]->internalData().get<NodePinGui>();
            auto socket = helper::get_socket_from<DataNodePin, DataLinkInOutPin, DataOutPin>(pin_src);
            if(!socket) continue;

            m_links.push_back(LinkGui::SPtr(new LinkGui(this, socket)));
        }
    }
}

bool SocketGroup_In::canConnect(BaseSocket * p) { return false; }
void SocketGroup_In::connect(BaseSocket * p) {}
void SocketGroup_In::disconnect(BaseSocket * p) {}
void SocketGroup_In::update_links() {}

bool SocketGroup_Out::canConnect(BaseSocket * p) { return false; }
void SocketGroup_Out::connect(BaseSocket * p) {}
void SocketGroup_Out::disconnect(BaseSocket * p) {}
void SocketGroup_Out::update_links() {}

}

