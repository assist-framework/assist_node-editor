#include <assist/visual/drawing/SocketSignalFactory.h>

namespace assist::visual {

std::unordered_map<unsigned long, SocketSignalFactory::Constructor>* SocketSignalFactory::s_factories = nullptr;

BaseSocket* SocketSignalFactory::create(std::type_info const& type, core::BaseLocalTask* owner) {
    if(!s_factories)
        s_factories = new std::unordered_map<unsigned long, Constructor>;
    
    auto it = s_factories->find(type.hash_code());
    if(it != s_factories->end())
        return it->second(owner);
    return nullptr;
}

}