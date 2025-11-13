#pragma once

#include "assist/visual/drawing/Socket.h"
#include "assist/visual/drawing/NodePinGui.h"
#include <concepts>

namespace assist::visual {
namespace helper {

/// @tparam AllowedSocket A list of all allowed pin type
template<typename ...AllowedPin>
BaseSocket* get_socket_from(NodePinGui::SPtr pin_src) {
    BaseSocket* socket = nullptr;
    ([&pin_src, &socket](){
        if (auto data_n = std::dynamic_pointer_cast<AllowedPin>(pin_src)) {
            if constexpr (std::is_same<AllowedPin, SignalOutPin>{}())
                socket = data_n->getOutSocket();
            else
                socket = data_n->getDataSocket();
        }
    }(), ...);

    return socket;
}

/// @tparam AllowedSocket A list of all allowed pin type
template<typename ...AllowedPin>
BaseSocket* get_socket_to(NodePinGui::SPtr pin_dst) {
    BaseSocket* socket = nullptr;
    
    ([&pin_dst, &socket](){
        if (auto data_n = std::dynamic_pointer_cast<AllowedPin>(pin_dst))
            socket = data_n->getInSocket();
    }(), ...);

    return socket;
}

/// @tparam AllowedSocket A list of all allowed pin type
template<typename ...AllowedPin>
void updateLinkFrom(BaseSocket* source, NodePinGui::SPtr pin_src) {
    auto * socket = get_socket_from<AllowedPin...>(pin_src);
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

/// @tparam AllowedSocket A list of all allowed pin type
template<typename ...AllowedPin>
void updateLinkTo(BaseSocket* source, NodePinGui::SPtr pin_dst) {
    auto * socket = get_socket_to<AllowedPin...>(pin_dst);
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

} // namespace helper
} // namespace assist::visual
