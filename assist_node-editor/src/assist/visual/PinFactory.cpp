#include "assist/core/model/Base.h"
#include "assist/core/model/BaseData.h"
#include "assist/core/model/BaseLinks.h"
#include "assist/core/model/links/Signals.h"
#include "assist/core/model/nodes/BaseNode.h"
#include "assist/visual/drawing/NodePinGui.h"
#include <assist/visual/PinFactory.h>

namespace assist::visual {

BaseDataNodePin::SPtr PinFactory::create(core::InternalDataOwner * d) {
    for (auto const& constructor : *getFactory()) {
        bool res_cast = core::helper::AbiCast::abi_dynamic_cast(d, typeid(core::InternalDataOwner), *constructor.first);
        if (res_cast) return constructor.second(d);
    }

    return nullptr;    
}

static int pinfactory = PinFactory::Register()
    .add<core::BaseDataNode, DataNodePin>()
    .add<core::BaseDataLinkIn, DataLinkInPin>()
    .add<core::BaseDataLinkOut, DataLinkOutPin>()
    .add<core::BaseDataLinkInOut, DataLinkInOutPin>()
    .add<core::BaseDataOut, DataOutPin>()
    .add<core::BaseSignalOut, SignalOutPin>()
    .add<core::BaseLocalTask, DataTaskPinGui>()
    .add<core::BaseDataListInput, DataListInputPin>()
    ;


}
