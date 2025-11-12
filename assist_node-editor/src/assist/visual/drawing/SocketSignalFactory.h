#pragma once

#include "assist/core/model/Base.h"
#include <assist/visual/drawing/Socket.h>
#include <unordered_map>

namespace assist::visual {

struct SocketSignalFactory {
    typedef BaseSocket*(*Constructor)(core::BaseLocalTask* /*owner*/);

    static BaseSocket* create(std::type_info const& type, core::BaseLocalTask* owner);

    static SocketSignalFactory register_entry() {
        return SocketSignalFactory();
    }

    template<typename Socket_t>
    SocketSignalFactory& add_socket_to_type(std::type_info const& type) {
        if(!s_factories)
            s_factories = new std::unordered_map<unsigned long, Constructor>;
        
        s_factories->try_emplace(type.hash_code(), [](core::BaseLocalTask* owner) -> BaseSocket* {
            return new Socket_t(owner);
        });

        return *this;
    }

    inline operator int() const { return 0; }

private:
    static std::unordered_map<unsigned long, Constructor>* s_factories;
};

}