#pragma once

#include "assist/core/model/BaseData.h"
#include <assist/core/model/Base.h>
#include <assist/visual/drawing/NodePinGui.h>

#include <unordered_map>

namespace assist::visual {

class PinFactory {
public:
    typedef BaseDataNodePin::SPtr(*Constructor)(core::BaseDataSignal*);

    static std::unordered_map<std::type_info const*, Constructor> * getFactory() {
        static std::unordered_map<std::type_info const*, Constructor>* m_creators = nullptr;

        if (m_creators == NULL) m_creators = new std::unordered_map<std::type_info const*, Constructor>();
        return m_creators;
    }

    class Register {
    public:
        template<class Model_t, class Pin_t>
        Register& add() {
            getFactory()->try_emplace(&typeid(Model_t), [](core::BaseDataSignal* owner) -> BaseDataNodePin::SPtr {
                Model_t * o = dynamic_cast<Model_t*>(owner);
                return BaseDataNodePin::SPtr(new Pin_t(o));
            });
            return *this;
        }

        operator int() { return 0; }
    };

    static BaseDataNodePin::SPtr create(core::BaseDataSignal * d);

private:
    PinFactory() {}
};


}
