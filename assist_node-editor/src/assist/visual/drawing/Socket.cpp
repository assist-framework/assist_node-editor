#include "assist/core/components/RTScheduler.h"
#include "assist/core/helper/Cast.h"
#include "assist/core/model/Base.h"
#include "assist/core/model/BaseData.h"
#include "assist/core/model/BaseLinks.h"
#include "assist/core/model/links/Signals.h"
#include "assist/core/model/tasks/TaskEvent.h"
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

bool SocketDataNode_In::canConnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        return m_owner->canConnect(socket->getOwner());
    return false;
}
void SocketDataNode_In::connect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->connect(socket->getOwner());
}
void SocketDataNode_In::disconnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->disconnect(socket->getOwner());
}
void SocketDataNode_In::update_links() {
    if (auto input = m_owner->getLinked()) {
        auto pin_dst = input->internalData().get<NodePinGui>();

        helper::updateLinkFrom<DataNodePin, DataLinkInOutPin, DataOutPin>(this, pin_dst);
    } else
        m_links.clear();
}

bool SocketDataLinkInOut_In::canConnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        return m_owner->canConnect(socket->getOwner());
    return false;
}
void SocketDataLinkInOut_In::connect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->connect(socket->getOwner());
}
void SocketDataLinkInOut_In::disconnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->disconnect(socket->getOwner());
}
void SocketDataLinkInOut_In::update_links() {
    if (auto input = m_owner->getLinked()) {
        auto pin_dst = input->internalData().get<NodePinGui>();

        helper::updateLinkFrom<DataNodePin, DataLinkInOutPin, DataOutPin>(this, pin_dst);
    } else
        m_links.clear();
}

bool SocketData_Out::canConnect(BaseSocket * /*p*/ ) { return false; }
void SocketData_Out::connect(BaseSocket * /*p*/ ) {}
void SocketData_Out::disconnect(BaseSocket * /*p*/ ) {}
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

        helper::updateLinkFrom<BaseDataNodePin>(this, pin_dst);
    } else
        m_links.clear();
}

bool SocketLink_Out::canConnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<BaseSocketData_In*>(p))
        return m_owner->canConnect(socket->getOwner());
    // else if(auto * socket = dynamic_cast<SocketLinkInOut_In*>(p))
    //     return m_owner->canConnect(socket->getOwner());
    return false;
}
void SocketLink_Out::connect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<BaseSocketData_In*>(p))
        m_owner->connect(socket->getOwner());
    // if(auto * socket = dynamic_cast<SocketLinkInOut_In*>(p))
    //     m_owner->connect(socket->getOwner());
}
void SocketLink_Out::disconnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<BaseSocketData_In*>(p))
        m_owner->disconnect(socket->getOwner());
    // if(auto * socket = dynamic_cast<SocketLinkInOut_In*>(p))
    //     m_owner->disconnect(socket->getOwner());
}
void SocketLink_Out::update_links() {
    if (m_owner->getLinked()) {
        auto pin_dst = m_owner->getLinked()->internalData().get<NodePinGui>();

        helper::updateLinkTo<DataNodePin, DataLinkInOutPin>(this, pin_dst);
    } else
        m_links.clear();
}

template<typename ...Ts>
core::BaseConnectable* get_socket_owner(BaseSocket * socket) {
    core::BaseConnectable* res = nullptr;
    ([&res, socket](){
        if(auto s = dynamic_cast<Ts*>(socket))
            res = s->getOwner();
    }(), ...);
    return res;
}

bool SocketSignal_In::canConnect(BaseSocket * p) {
    if(auto socket = dynamic_cast<SocketSignal_Out*>(p)) {
        for(core::BaseTaskInput * task_input : m_owner->getPolicy()->get_inputs()) {
            if(task_input->typeInfo() != m_register_on_signal)
                continue;

            auto* input = dynamic_cast<core::TaskInput_OnBaseSignal*>(task_input);
            return input->canConnect(socket->getOwner());
        }
    } else if(auto socket = dynamic_cast<SocketData_Out*>(p)) {
        for(core::BaseTaskInput * task_input : m_owner->getPolicy()->get_inputs()) {
            if(task_input->typeInfo() != m_register_on_signal)
                continue;

            auto* input = dynamic_cast<core::TaskInput_OnBaseSignal*>(task_input);
            return input->canConnect(socket->getOwner());
        }
    } 
    return false;
}
void SocketSignal_In::connect(BaseSocket * p) {
    if(auto socket = dynamic_cast<SocketSignal_Out*>(p)) {
        for(core::BaseTaskInput * task_input : m_owner->getPolicy()->get_inputs()) {
            if(task_input->typeInfo() != m_register_on_signal)
                continue;

            auto* input = dynamic_cast<core::TaskInput_OnBaseSignal*>(task_input);
            input->connect(socket->getOwner());
        }
    } else if(auto socket = dynamic_cast<SocketData_Out*>(p)) {
        for(core::BaseTaskInput * task_input : m_owner->getPolicy()->get_inputs()) {
            if(task_input->typeInfo() != m_register_on_signal)
                continue;

            auto* input = dynamic_cast<core::TaskInput_OnBaseSignal*>(task_input);
            input->connect(socket->getOwner());
        }
    }
}
void SocketSignal_In::disconnect(BaseSocket * p) {
    if(auto socket = dynamic_cast<SocketSignal_Out*>(p)) {
        for(core::BaseTaskInput * task_input : m_owner->getPolicy()->get_inputs()) {
            if(task_input->typeInfo() != m_register_on_signal)
                continue;

            auto* input = dynamic_cast<core::TaskInput_OnBaseSignal*>(task_input);
            input->disconnect(socket->getOwner());
        }
    } else if(auto socket = dynamic_cast<SocketData_Out*>(p)) {
        for(core::BaseTaskInput * task_input : m_owner->getPolicy()->get_inputs()) {
            if(task_input->typeInfo() != m_register_on_signal)
                continue;

            auto* input = dynamic_cast<core::TaskInput_OnBaseSignal*>(task_input);
            input->disconnect(socket->getOwner());
        }
    }
}
void SocketSignal_In::update_links() {
    std::vector<core::BaseConnectable*> incoming_links;

    for(core::BaseTaskInput* input : m_owner->getPolicy()->get_inputs()) {
        auto owner = dynamic_cast<core::TaskInput_OnBaseSignal*>(input);
        if(!owner
        || owner->typeInfo() != m_register_on_signal)
                continue;
        
        incoming_links.insert(incoming_links.begin(), owner->get_linked_signals().begin(), owner->get_linked_signals().end());
        incoming_links.insert(incoming_links.begin(), owner->get_linked_datas().begin(), owner->get_linked_datas().end());
    }

    if(incoming_links.empty()) {
        m_links.clear();
        return;
    }
    std::vector<bool> handled_links(incoming_links.size(), false); // to avoid a second loop when adding unregistered links

    auto registered_link = m_links.begin();
    while(registered_link != m_links.end()) { // while loop on iterator to allow O(1) deletion if no match found
        bool found = false;
        for(size_t i = 0 ; i < incoming_links.size(); ++i) {
            if(handled_links[i])
                continue;

            auto pin_src = incoming_links[i]->internalData().get<NodePinGui>();
            auto socket = helper::get_socket_from<DataNodePin, DataLinkInOutPin, DataOutPin, SignalOutPin>(pin_src);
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
            auto socket = helper::get_socket_from<DataNodePin, DataLinkInOutPin, DataOutPin, SignalOutPin>(pin_src);
            if(!socket) continue;
            
            m_links.push_back(LinkGui::SPtr(new LinkGui(this, socket)));
        }
    }
}

static int socketOnAnySignal = RegisterSignalSocket().add_socket<SocketOnAnySignal, core::TaskInput_OnAnySignal>();
static int socketOnSignal = RegisterSignalSocket().add_socket<SocketOnSignal, core::TaskInput_OnBaseSignal>();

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
            if(handled_links[i])
                continue;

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

