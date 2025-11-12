#include "assist/core/model/tasks/TaskInputs.h"
#include "assist/visual/drawing/Socket.h"
#include <assist/visual/drawing/SocketSignalFactory.h>
#include <typeinfo>

namespace assist::visual {

std::unordered_map<unsigned long, SocketSignalFactory::Constructor>* SocketSignalFactory::s_factories = nullptr;

BaseSocket* SocketSignalFactory::create(std::type_info const& type, core::BaseLocalTask* owner) {
    auto it = s_factories->find(type.hash_code());
    if(it != s_factories->end())
        return it->second(owner);
    return nullptr;
}

int socketSig = SocketSignalFactory::register_entry().add_socket_to_type<SocketSignal_In>(typeid(core::TaskInput_OnAnySignal));

}