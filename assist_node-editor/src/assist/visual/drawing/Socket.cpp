#include "assist/core/model/Base.h"
#include "assist/core/model/BaseData.h"
#include "assist/core/model/BaseLinks.h"
#include "assist/visual/drawing/NodePinGui.h"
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

bool SocketLinkInOut_In::canConnect(BaseSocket * p) { return false; }
void SocketLinkInOut_In::connect(BaseSocket * p) {}
void SocketLinkInOut_In::disconnect(BaseSocket * p) {}
void SocketLinkInOut_In::update_links() {}

bool SocketLinkInOut_Out::canConnect(BaseSocket * p) { return false; }
void SocketLinkInOut_Out::connect(BaseSocket * p) {}
void SocketLinkInOut_Out::disconnect(BaseSocket * p) {}
void SocketLinkInOut_Out::update_links() {}

bool SocketDataNode_In::canConnect(BaseSocket * p) { 
    // prevent infinite loop
    if(auto incoming_socket = dynamic_cast<SocketDataNode_Out*>(p)) {
        core::BaseConnectable* incoming = incoming_socket->getOwner();
        while(incoming->hasInput())
        {
            // only one input possible
            incoming = *incoming->getInputs().begin();
            if(incoming == m_owner)
                return false;
        }
        return true;
    } 
    return dynamic_cast<SocketDataLinkOut*>(p);
}

void SocketDataNode_In::connect(BaseSocket * p) {
    if (auto* socket = dynamic_cast<SocketDataNode_Out*>(p))
        m_owner->addInput(socket->getOwner());
    else if (auto* socket = dynamic_cast<SocketDataLinkOut*>(p)) 
        m_owner->addInput(socket->getOwner()); // not working : SocketDataLinkOut's owner is not a BaseDataSignal
}
void SocketDataNode_In::disconnect(BaseSocket * p) {
    if (auto* socket = dynamic_cast<SocketDataNode_Out*>(p)) {
        m_owner->delInput(socket->getOwner());
    }
    else if (auto* socket = dynamic_cast<SocketDataLinkOut*>(p)) {
        m_owner->delInput(socket->getOwner());
    }
}
void SocketDataNode_In::update_links() {
    if (m_owner->hasInput()) {
        // only one input possible
        std::cout << "hey\n";
        if(auto incoming_node = dynamic_cast<core::SignalContainer*>(*m_owner->getInputs().begin())) {
            auto pid_dst =  incoming_node->internalData().get<NodePinGui>();

            BaseSocket * socket = nullptr;
            if (auto data_n = std::dynamic_pointer_cast<DataNodePin>(pid_dst))
                socket = data_n->getOutSocket();
            if (auto data_n = std::dynamic_pointer_cast<DataLinkOutPin>(pid_dst))
                socket = data_n->getOutSocket();

            if(!socket)
            {
                std::cout << "nop\n";
                goto no_input;
            }

            if (m_links.empty()) {
                m_links.push_back(LinkGui::SPtr(new LinkGui(this,socket)));
                return;
            } else if (m_links.size() == 1) {
                LinkGui * link = m_links[0].get();
                if (link->getInputSocket() != this || link->getOutputSocket() != socket) {
                    m_links[0] = LinkGui::SPtr(new LinkGui(this,socket));
                }
                return;
            } else {
                m_links.clear();
                m_links.push_back(LinkGui::SPtr(new LinkGui(this,socket)));
                return;
            }
        }
    }
no_input:
    m_links.clear();
}

bool SocketDataNode_Out::canConnect(BaseSocket * p) { return false; }
void SocketDataNode_Out::connect(BaseSocket * p) {}
void SocketDataNode_Out::disconnect(BaseSocket * p) {}
void SocketDataNode_Out::update_links() {}

bool SocketDataLinkIn::canConnect(BaseSocket * p) {
    if (auto * socket = dynamic_cast<SocketDataNode_Out*>(p)) {
        return m_owner->canAddInput(socket->getOwner());
    }
    return false;
}

void SocketDataLinkIn::connect(BaseSocket * p) {
    if (auto * socket = dynamic_cast<SocketDataNode_Out*>(p)) {
        m_owner->addInput(socket->getOwner());
    }
}

void SocketDataLinkIn::disconnect(BaseSocket * p) {
    if (auto * socket = dynamic_cast<SocketDataNode_Out*>(p)) {
        m_owner->delInput(socket->getOwner());
    }
}

void SocketDataLinkIn::update_links() {
    if (m_owner->getLinked()) {
        auto pid_dst = m_owner->getLinked()->internalData().get<NodePinGui>();

        if (auto data_n = std::dynamic_pointer_cast<DataNodePin>(pid_dst)) {
            auto * socket = data_n->getOutSocket();

            if (m_links.empty()) {
                m_links.push_back(LinkGui::SPtr(new LinkGui(this,socket)));
                return;
            } else if (m_links.size() == 1) {
                LinkGui * link = m_links[0].get();
                if (link->getInputSocket() != this || link->getOutputSocket() != socket) {
                        m_links.clear();
                        m_links.push_back(LinkGui::SPtr(new LinkGui(this,socket)));
                }
                return;
            } else {
                m_links.clear();
                m_links.push_back(LinkGui::SPtr(new LinkGui(this,socket)));
                return;
            }
        }
    }
    m_links.clear();
}

bool SocketDataLinkOut::canConnect(BaseSocket * p) {
    if (auto * socket = dynamic_cast<SocketDataNode_In*>(p)) {
        return m_owner->canAddOutput(socket->getOwner());
    }
    return false;
}

void SocketDataLinkOut::connect(BaseSocket * p) {
    if (auto * socket = dynamic_cast<SocketDataNode_In*>(p)) {
        m_owner->addOutput(socket->getOwner());
    }
}

void SocketDataLinkOut::disconnect(BaseSocket * p) {
    if (auto * socket = dynamic_cast<SocketDataNode_In*>(p)) {
        m_owner->delOutput(socket->getOwner());
    }
}

void SocketDataLinkOut::update_links() {
    if (m_owner->getLinked()) {
        auto pid_dst = m_owner->getLinked()->internalData().get<NodePinGui>();

        if (auto data_n = std::dynamic_pointer_cast<DataNodePin>(pid_dst)) {
            auto * socket = data_n->getInSocket();

            if (m_links.empty()) {
                m_links.push_back(LinkGui::SPtr(new LinkGui(socket,this)));
                return;
            } else if (m_links.size() == 1) {
                LinkGui * link = m_links[0].get();
                if (link->getInputSocket() != socket || link->getOutputSocket() != this) {
                        m_links.clear();
                        m_links.push_back(LinkGui::SPtr(new LinkGui(socket,this)));
                }
                return;
            } else {
                m_links.clear();
                m_links.push_back(LinkGui::SPtr(new LinkGui(socket,this)));
                return;
            }
        }
    }
    m_links.clear();
}

bool SocketTaskInSig::canConnect(BaseSocket * p) { return true; }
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

