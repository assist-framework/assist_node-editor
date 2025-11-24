#pragma once

#include "assist/core/model/BaseData.h"
#include <assist/core/model/Base.h>
#include <assist/visual/drawing/NodePinGui.h>

#include <unordered_map>

namespace assist::visual {

class PinFactory {
public:
    typedef std::function<NodePinGui::SPtr(core::InternalDataOwner*)> Constructor;

    static std::unordered_map<std::type_info const*, Constructor> * getFactory() {
        static std::unordered_map<std::type_info const*, Constructor>* m_creators = nullptr;

        if (m_creators == NULL) m_creators = new std::unordered_map<std::type_info const*, Constructor>();
        return m_creators;
    }

    class Register {
    public:
        template<class Model_t, class Pin_t>
        Register& add(NodePinGui::Visibility const& default_visibility = NodePinGui::Visibility::user) {
            getFactory()->try_emplace(&typeid(Model_t), [default_visibility](core::InternalDataOwner* owner) -> NodePinGui::SPtr {
                Model_t * o = dynamic_cast<Model_t*>(owner);
                return NodePinGui::SPtr(new Pin_t(o, default_visibility));
            });
            return *this;
        }

        operator int() { return 0; }
    };

    static NodePinGui::SPtr create(core::InternalDataOwner * d);

private:
    PinFactory() {}
};


}
