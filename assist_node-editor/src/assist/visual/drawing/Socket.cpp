#include "assist/core/model/Base.h"
#include "assist/core/model/BaseData.h"
#include "assist/core/model/BaseLinks.h"
#include "assist/core/model/links/Signals.h"
#include "assist/core/model/tasks/TaskInputs.h"
#include "assist/visual/drawing/NodePinGui.h"
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeEditor.h>

namespace assist::visual {

const char * BaseSocket::getName() {
    return get_pin()->getName();
}

void BaseSocket::notify_connected(BaseSocket* ) {
    is_forced_visible = true;
}

void BaseSocket::draw(BaseNodeViewer * fw) {
    if (!isVisible()) {
        ImGui::Dummy(ImVec2(0,0));
        return;
    }

    if (!NodeEditor::registerPinId(m_ID, "BaseSocket::draw")) {
        ImGui::Dummy(ImVec2(0,0));
        is_forced_visible = false;
        return;
    }

    if (type()==OUTPUT) ed::BeginPin(m_ID, ed::PinKind::Output);
    else ed::BeginPin(m_ID, ed::PinKind::Input);
    drawIcon();
    ed::EndPin();

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
        ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
        fw->draw_tool_tip(getConnectable(),[this](){
            print_insight();
        });
    }

    is_forced_visible = false;
}

static void updateLinkFrom(BaseSocket* source, NodePinGui * pin_src) {
    auto pin = dynamic_cast<OutputPin*>(pin_src);
    if(!pin) return; // shouldn't happen
    
    auto * socket = pin->getOutSocket();
    if(!socket) return;
    std::vector<LinkGui::SPtr> & links = source->get_raw_links();

    if (links.empty()) {
        links.push_back(LinkGui::SPtr(new LinkGui(source,socket)));
    } else if (links.size() == 1) {
        LinkGui * link = links[0].get();
        if (link->getInputSocket() != source || link->getOutputSocket() != socket) {
            links.clear();
            links.push_back(LinkGui::SPtr(new LinkGui(source,socket)));
        }
    } else {
        links.clear();
        links.push_back(LinkGui::SPtr(new LinkGui(source, socket)));
    }
}

static void updateLinkTo(BaseSocket* source, NodePinGui * pin_dst) {
    auto pin = dynamic_cast<InputPin*>(pin_dst);
    if(!pin) return; // shouldn't happen

    auto * socket = pin->getInSocket();
    if(!socket) return;
    std::vector<LinkGui::SPtr> & links = source->get_raw_links();

    if (links.empty()) {
        links.push_back(LinkGui::SPtr(new LinkGui(socket, source)));
    } else if (links.size() == 1) {
        LinkGui * link = links[0].get();
        if (link->getOutputSocket() != source || link->getInputSocket() != socket) {
            links.clear();
            links.push_back(LinkGui::SPtr(new LinkGui(socket, source)));
        }
    } else {
        links.clear();
        links.push_back(LinkGui::SPtr(new LinkGui(socket, source)));
    }
}

bool SocketData_InOut::canConnect(BaseSocket * p, std::stringstream* err) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        return m_owner->canConnect(socket->getOwner(),err);
    return false;
}
void SocketData_InOut::connect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->connect(socket->getOwner());
}
void SocketData_InOut::disconnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->disconnect(socket->getOwner());
}
void SocketData_InOut::update_links() {
    auto pin = NodeEditor::toPinGui(m_owner->getLinked());
    if(pin)
        updateLinkFrom(this, pin);
    else
        m_links.clear();
}

bool SocketData_In::canConnect(BaseSocket * , std::stringstream* ) {
    return false;
}
void SocketData_In::connect(BaseSocket * ) {}

void SocketData_In::disconnect(BaseSocket * ) {}

void SocketData_In::update_links() {}

bool SocketData_Out::canConnect(BaseSocket * p, std::stringstream* err) {
    if(auto socket = dynamic_cast<SocketSignal_In*>(p)) {
        return getOwner()->canConnect(socket->getOwner(),err);
    }
    return false;
}

void SocketData_Out::connect(BaseSocket * p ) {
    if(auto socket = dynamic_cast<SocketSignal_In*>(p)) {
        return getOwner()->connect(socket->getOwner());
    }
}
void SocketData_Out::disconnect(BaseSocket * p ) {
    if(auto socket = dynamic_cast<SocketSignal_In*>(p)) {
        return getOwner()->disconnect(socket->getOwner());
    }
}

void SocketData_Out::update_links() {}

bool SocketLink_In::canConnect(BaseSocket * p, std::stringstream *err) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        return m_owner->canConnect(socket->getOwner(),err);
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
    auto pin = NodeEditor::toPinGui(m_owner->getLinked());
    if (pin) {
        updateLinkFrom(this, pin);
    } else
        m_links.clear();
}

bool SocketLink_Out::canConnect(BaseSocket * p, std::stringstream *err) {
    if(auto * socket = dynamic_cast<SocketData_InOut*>(p))
        return m_owner->canConnect(socket->getOwner(),err);
    else if(auto * socket = dynamic_cast<SocketData_In*>(p))
        return m_owner->canConnect(socket->getOwner(),err);
    return false;
}
void SocketLink_Out::connect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_InOut*>(p))
        m_owner->connect(socket->getOwner());
    else if(auto * socket = dynamic_cast<SocketData_In*>(p))
        m_owner->connect(socket->getOwner());
}
void SocketLink_Out::disconnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_InOut*>(p))
        m_owner->disconnect(socket->getOwner());
    else if(auto * socket = dynamic_cast<SocketData_In*>(p))
        m_owner->disconnect(socket->getOwner());
}
void SocketLink_Out::update_links() {
    auto pin = NodeEditor::toPinGui(m_owner->getLinked());
    if (pin) {
        updateLinkTo(this, pin);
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

bool SocketSignal_In::canConnect(BaseSocket* , std::stringstream* /*err*/) {
    // if(auto socket = dynamic_cast<SocketSignal_Out*>(p)) {
    //     auto* input = dynamic_cast<core::TaskInput_BaseConnectable*>(m_owner);
    //     return input->canConnect(socket->getOwner());
    // } else if(auto socket = dynamic_cast<SocketData_Out*>(p)) {
    //     auto* input = dynamic_cast<core::TaskInput_BaseConnectable*>(m_owner);
    //     return input->canConnect(socket->getOwner());
    // }
//    if (err) *err << "Connection failed: input socket type is not supported.";
    return false;
}

void SocketSignal_In::connect(BaseSocket * ) {
    // if(auto socket = dynamic_cast<SocketSignal_Out*>(p)) {
    //     auto* input = dynamic_cast<core::TaskInput_BaseConnectable*>(m_owner);
    //     input->connect(socket->getOwner());
    // } else if(auto socket = dynamic_cast<SocketData_Out*>(p)) {
    //     auto* input = dynamic_cast<core::TaskInput_BaseConnectable*>(m_owner);
    //     input->connect(socket->getOwner());
    // }
}
void SocketSignal_In::disconnect(BaseSocket * ) {
    // if(auto socket = dynamic_cast<SocketSignal_Out*>(p)) {
    //     auto* input = dynamic_cast<core::TaskInput_BaseConnectable*>(m_owner);
    //     input->disconnect(socket->getOwner());
    // } else if(auto socket = dynamic_cast<SocketData_Out*>(p)) {
    //     auto* input = dynamic_cast<core::TaskInput_BaseConnectable*>(m_owner);
    //     input->disconnect(socket->getOwner());
    // }
}
void SocketSignal_In::update_links() {
    std::set<core::BaseConnectable*> incoming_links;

    for (auto it = m_owner->getConnectectedSignals().cbegin();it!=m_owner->getConnectectedSignals().cend();it++) {
        if (auto c = dynamic_cast<core::BaseConnectable*>((*it)->getOwner())) {
            incoming_links.insert(c);
        }
    }

    // incoming_links.insert(incoming_links.begin(), m_owner->get_linked_signals().begin(), m_owner->get_linked_signals().end());
    // incoming_links.insert(incoming_links.begin(), m_owner->get_linked_datas().begin(), m_owner->get_linked_datas().end());

    if(incoming_links.empty()) {
        m_links.clear();
        return;
    }

    std::set<core::BaseConnectable*> handled_links; // to avoid a second loop when adding unregistered links

    auto registered_link = m_links.begin();
    while(registered_link != m_links.end()) { // while loop on iterator to allow O(1) deletion if no match found
        bool found = false;
        for(auto it = incoming_links.cbegin();it!=incoming_links.cend(); it++) {
            if(handled_links.find(*it) != handled_links.cend()) continue;

            auto pin = NodeEditor::toPinGui<OutputPin>(*it);
            if(!pin) continue;
            auto* socket = pin->getOutSocket();
            if(!socket) continue;

            if(socket == registered_link->get()->getOutputSocket()) {
                found = true;
                handled_links.insert(*it);
                break;
            }
        }
        if(!found) {
            if (registered_link == m_links.end() - 1) {
                m_links.pop_back();
                registered_link = m_links.end();
            } else {
                (*registered_link) = m_links.back();
                m_links.pop_back();
            }
        } else {
            ++registered_link;
        }
    }

    if(m_links.size() != incoming_links.size()) { // some links have to be added
        for(auto it = incoming_links.cbegin();it!=incoming_links.cend(); it++) {
            if(handled_links.find(*it) != handled_links.cend()) continue;

            auto pin = NodeEditor::toPinGui<OutputPin>(*it);
            if(!pin) continue;
            auto* socket = pin->getOutSocket();
            if(!socket) continue;

            m_links.push_back(LinkGui::SPtr(new LinkGui(this, socket)));
        }
    }
}

bool SocketSignal_Out::canConnect(BaseSocket * p, std::stringstream *err) {
    if(auto socket = dynamic_cast<SocketSignal_In*>(p)) {
        return getOwner()->canConnect(socket->getOwner(),err);
    }
    return false;
}

void SocketSignal_Out::connect(BaseSocket * p) {
    if(auto socket = dynamic_cast<SocketSignal_In*>(p)) {
        return getOwner()->connect(socket->getOwner());
    }
}

void SocketSignal_Out::disconnect(BaseSocket * p) {
    if(auto socket = dynamic_cast<SocketSignal_In*>(p)) {
        return getOwner()->disconnect(socket->getOwner());
    }
}

void SocketSignal_Out::update_links() {}

bool SocketListInput::canConnect(BaseSocket * p, std::stringstream *err) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        return m_owner->canConnect(socket->getOwner(),err);
    return false;
}
void SocketListInput::connect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->connect(socket->getOwner());
}
void SocketListInput::disconnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_Out*>(p))
        m_owner->disconnect(socket->getOwner());
}

void SocketListInput::update_links() {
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

            auto pin = NodeEditor::toPinGui<OutputPin>(incoming_links[i]);
            if(!pin) continue;
            auto* socket = pin->getOutSocket();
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

            auto pin = NodeEditor::toPinGui<OutputPin>(incoming_links[i]);
            if(!pin) continue;
            auto* socket = pin->getOutSocket();
            if(!socket) continue;

            m_links.push_back(LinkGui::SPtr(new LinkGui(this, socket)));
        }
    }
}


bool SocketListOutput::canConnect(BaseSocket * p, std::stringstream *err) {
    if(auto * socket = dynamic_cast<SocketData_InOut*>(p))
        return m_owner->canConnect(socket->getOwner(),err);
    else if(auto * socket = dynamic_cast<SocketData_In*>(p))
        return m_owner->canConnect(socket->getOwner(),err);
    return false;
}
void SocketListOutput::connect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_InOut*>(p))
        m_owner->connect(socket->getOwner());
    else if(auto * socket = dynamic_cast<SocketData_In*>(p))
        m_owner->connect(socket->getOwner());
}
void SocketListOutput::disconnect(BaseSocket * p) {
    if(auto * socket = dynamic_cast<SocketData_InOut*>(p))
        m_owner->disconnect(socket->getOwner());
    else if(auto * socket = dynamic_cast<SocketData_In*>(p))
        m_owner->disconnect(socket->getOwner());
}

void SocketListOutput::update_links() {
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

            auto pin = NodeEditor::toPinGui<InputPin>(incoming_links[i]);
            if(!pin) continue;
            auto* socket = pin->getInSocket();
            if(!socket) continue;

            if(socket == registered_link->get()->getInputSocket()) {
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

            auto pin = NodeEditor::toPinGui<InputPin>(incoming_links[i]);
            if(!pin) continue;
            auto* socket = pin->getInSocket();
            if(!socket) continue;

            m_links.push_back(LinkGui::SPtr(new LinkGui(socket,this)));
        }
    }
}

}
