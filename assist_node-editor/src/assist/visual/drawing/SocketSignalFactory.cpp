#include "assist/core/model/tasks/TaskInputs.h"
#include <assist/core/helper/Cast.h>
// #include <assist/core/model/tasks/TaskInputs.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/SocketSignalFactory.h>
#include <typeindex>

namespace assist::visual {

SocketSignal_In* SocketSignalFactory::create(core::BaseTaskInput* task_input) {
    for (auto it=getFactory()->cbegin();it!=getFactory()->cend();it++) {
        bool res_cast = core::helper::AbiCast::abi_dynamic_cast(task_input,typeid(core::BaseTaskInput),*it->first);
        if (res_cast) return it->second(task_input);
    }

    return NULL;
}

}
