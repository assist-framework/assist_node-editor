#include <assist/core/helper/Cast.h>
// #include <assist/core/model/tasks/TaskInputs.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/SocketSignalFactory.h>
#include <typeinfo>

namespace assist::visual {

std::unordered_map<unsigned long, SocketSignalFactory::Constructor>* SocketSignalFactory::s_factories = nullptr;

SocketSignal_In* SocketSignalFactory::create(std::type_info const& type, core::BaseLocalTask* owner) {
    unsigned long key = type.hash_code();
    if(core::helper::AbiCast::can_UpCast(type, typeid(core::TaskInput_OnBaseSignal)))
        key = typeid(core::TaskInput_OnBaseSignal).hash_code();
        
    auto it = s_factories->find(key);
    if(it != s_factories->end())
        return it->second(owner, type);
    
    return nullptr;
}

}
