#include "assist/visual/drawing/Socket.h"
#include "assist/visual/drawing/NodePinGui.h"

namespace assist::visual {
namespace helper {

/// @tparam AllowedSocket A list of all allowed socket type
/// @tparam OwnerType Automatically deduced
template<typename ...AllowedSocket, typename OwnerType>
bool canConnectFrom(OwnerType * owner, BaseSocket * socket) {
    bool res = false;
    // run the lambda on all AllowedSocket type
    ((res |= [owner, socket](){
        if(auto * s = dynamic_cast<AllowedSocket*>(socket))
            return owner->canAddInput(s->getOwner());
        return false;
    }()), ...);
    
    return res;
}

/// @tparam AllowedSocket A list of all allowed socket type
/// @tparam OwnerType Automatically deduced
template<typename ...AllowedSocket, typename OwnerType>
bool canConnectTo(OwnerType * owner, BaseSocket * socket) {
    bool res = false;
    // run the lambda on all AllowedSocket type
    ((res |= [owner, socket](){
        if(auto * s = dynamic_cast<AllowedSocket*>(socket))
            return owner->canAddOutput(s->getOwner());
        return false;
    }()), ...);
    
    return res;
}

/// @tparam AllowedSocket A list of all allowed socket type
/// @tparam OwnerType Automatically deduced
template<typename ...AllowedSocket, typename OwnerType>
void connectFrom(OwnerType * owner, BaseSocket * socket)
{
    // run the lambda on all AllowedSocket type
    (([&owner, &socket](){
        if (auto * s = dynamic_cast<AllowedSocket*>(socket))
            owner->addInput(s->getOwner());
    }()), ...);
}

/// @tparam AllowedSocket A list of all allowed socket type
/// @tparam src_t Automatically deduced
template<typename ...AllowedSocket, typename OwnerType>
void connectTo(OwnerType * owner, BaseSocket * socket)
{
    // run the lambda on all AllowedSocket type
    (([&owner, &socket](){
        if (auto * s = dynamic_cast<AllowedSocket*>(socket))
            owner->addOutput(s->getOwner());
    }()), ...);
}

/// @tparam AllowedSocket A list of all allowed socket type
/// @tparam OwnerType Automatically deduced
template<typename ...AllowedSocket, typename OwnerType>
void disconnectFrom(OwnerType * owner, BaseSocket * socket)
{
    // run the lambda on all AllowedSocket type
    (([&owner, &socket](){
        if (auto * s = dynamic_cast<AllowedSocket*>(socket))
            owner->delInput(s->getOwner());
    }()), ...);
}

/// @tparam AllowedSocket A list of all allowed socket type
/// @tparam OwnerType Automatically deduced
template<typename ...AllowedSocket, typename OwnerType>
void disconnectTo(OwnerType * owner, BaseSocket * socket)
{
    // run the lambda on all AllowedSocket type
    (([&owner, &socket](){
        if (auto * s = dynamic_cast<AllowedSocket*>(socket))
            owner->delOutput(s->getOwner());
    }()), ...);
}

/// @tparam AllowedSocket A list of all allowed pin type
template<typename ...AllowedPin>
void updateLinkFrom(BaseSocket* source, NodePinGui::SPtr pin_dst)
{
    (([&source, &pin_dst](){
        if (auto data_n = std::dynamic_pointer_cast<AllowedPin>(pin_dst)) {
            auto * socket = data_n->getOutSocket();
            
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
    }()), ...);
}

/// @tparam AllowedSocket A list of all allowed pin type
template<typename ...AllowedPin>
void updateLinkTo(BaseSocket* source, NodePinGui::SPtr pin_dst)
{
    (([&source, &pin_dst](){
        if (auto data_n = std::dynamic_pointer_cast<AllowedPin>(pin_dst)) {
            auto * socket = data_n->getInSocket();
            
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
    }()), ...);
}

} // namespace helper
} // namespace assist::visual