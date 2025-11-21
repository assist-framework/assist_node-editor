#pragma once

#include "assist/core/model/Base.h"
#include <assist/visual/drawing/Socket.h>
#include <typeindex>
#include <unordered_map>

namespace assist::visual {

struct SocketSignalFactory {
    typedef SocketSignal_In*(*Constructor)(core::BaseTaskInput* /*owner*/);

    static SocketSignal_In* create(core::BaseTaskInput* task_input);

protected:

    static std::unordered_map<const std::type_info *, Constructor>* getFactory() {
        static std::unordered_map<const std::type_info *, Constructor>* s_factories = NULL;
        if(!s_factories) s_factories = new std::unordered_map<const std::type_info *, Constructor>();
        return s_factories;
    }

    template<typename Model_t,typename Socket_t>
    static void add() {
        getFactory()->try_emplace(&typeid(Model_t), [](core::BaseTaskInput* owner) -> SocketSignal_In* {
            Model_t* model = dynamic_cast<Model_t*>(owner);
            return new Socket_t(model);
        });
    }

};

struct RegisterSignalSocket : private SocketSignalFactory {
    // template<typename Socket_t>
    // RegisterSignalSocket& add_socket(std::type_index const& type) {
    //     SocketSignalFactory::add<Socket_t>(type);
    //     return *this;
    // }

    template<typename Model_t, typename Socket_t>
    RegisterSignalSocket& add_socket() {
        SocketSignalFactory::add<Model_t,Socket_t>();
        return *this;
    }

    inline operator int() const { return 0; }
};

}
