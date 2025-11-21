#pragma once

#include "assist/core/model/Base.h"
#include <assist/visual/drawing/Socket.h>
#include <typeindex>
#include <unordered_map>

namespace assist::visual {

struct SocketSignalFactory {
    typedef SocketSignal_In*(*Constructor)(core::BaseLocalTask* /*owner*/, std::type_info const&);

    static SocketSignal_In* create(core::BaseTaskInput* task_input, core::BaseLocalTask* owner);

protected:
    template<typename Socket_t>
    static void add(std::type_index const& type) {
        if(!s_factories)
            s_factories = new std::unordered_map<std::type_index, Constructor>;

        s_factories->try_emplace(type, [](core::BaseLocalTask* owner, std::type_info const& registered_on) -> SocketSignal_In* {
            return new Socket_t(owner, registered_on);
        });
    }

private:
    static std::unordered_map<std::type_index, Constructor>* s_factories;
};

struct RegisterSignalSocket : private SocketSignalFactory {
    template<typename Socket_t>
    RegisterSignalSocket& add_socket(std::type_index const& type) {
        SocketSignalFactory::add<Socket_t>(type);
        return *this;
    }

    template<typename Socket_t, typename Signal_t>
    RegisterSignalSocket& add_socket() {
        SocketSignalFactory::add<Socket_t>(typeid(Signal_t));
        return *this;
    }

    inline operator int() const { return 0; }
};

}