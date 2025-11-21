#include "assist/core/model/tasks/TaskInputs.h"
#include <assist/core/helper/Cast.h>
// #include <assist/core/model/tasks/TaskInputs.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/SocketSignalFactory.h>
#include <typeindex>

namespace assist::visual {

std::unordered_map<std::type_index, SocketSignalFactory::Constructor>* SocketSignalFactory::s_factories = nullptr;

SocketSignal_In* SocketSignalFactory::create(core::BaseTaskInput* task_input, core::BaseLocalTask* owner) {
    std::type_index key = task_input->typeInfo();

    if(dynamic_cast<core::TaskInput_OnBaseSignal*>(task_input))
        key = typeid(core::TaskInput_OnBaseSignal);

    auto it = s_factories->find(key);
    if(it != s_factories->end())
        return it->second(owner, task_input->typeInfo());
    
    return nullptr;
}

}
