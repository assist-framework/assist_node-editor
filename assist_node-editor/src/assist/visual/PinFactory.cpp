#include <assist/visual/PinFactory.h>

namespace assist::visual {

BaseDataNodePin::SPtr PinFactory::create(core::BaseDataSignal * d) {
    for (auto const& constructor : *getFactory()) {
        bool res_cast = core::helper::AbiCast::abi_dynamic_cast(d, typeid(core::BaseTaskInput), *constructor.first);
        if (res_cast) return constructor.second(d);
    }

    return nullptr;    
}



}
