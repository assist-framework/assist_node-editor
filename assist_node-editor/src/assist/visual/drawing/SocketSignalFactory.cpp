#include <assist/core/helper/Cast.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/SocketSignalFactory.h>

namespace assist::visual {

SocketSignal_In* SocketSignalFactory::create(core::BaseTaskInput* task_input, NodePinGui* pin) {
    for (auto it=getFactory()->cbegin();it!=getFactory()->cend();it++) {
        bool res_cast = core::helper::AbiCast::abi_dynamic_cast(task_input,typeid(core::BaseTaskInput),*it->first);
        if (res_cast) return it->second(task_input, pin);
    }

    return NULL;
}

bool SocketSignalFactory::can_create(core::BaseTaskInput* task_input) {
    for (auto it=getFactory()->cbegin();it!=getFactory()->cend();it++) {
        if(core::helper::AbiCast::abi_dynamic_cast(task_input,typeid(core::BaseTaskInput),*it->first))
            return true;
    }

    return false;
}

}
