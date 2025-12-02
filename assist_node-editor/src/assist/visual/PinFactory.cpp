#include "assist/core/model/Base.h"
#include "assist/core/model/BaseData.h"
#include "assist/core/model/BaseLinks.h"
#include "assist/core/model/links/Signals.h"
#include "assist/core/model/nodes/BaseNode.h"
#include "assist/visual/drawing/NodePinGui.h"
#include <assist/visual/PinFactory.h>

namespace assist::visual {

template<typename Model_t, typename Pin_t>
static auto create(bool is_visible = true) {
    return [is_visible](Model_t* o) -> NodePinGui::SPtr {
        NodePinGui::SPtr ret = NodePinGui::SPtr(new Pin_t(o));
        ret->visibility = is_visible;
        return ret;
    };
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    PinFactory::add<core::BaseDataNode>(create<core::BaseDataNode, DataNodePin>());
    PinFactory::add<core::BaseDataLinkIn>(create<core::BaseDataLinkIn, DataLinkInPin>());
    PinFactory::add<core::BaseDataLinkOut>(create<core::BaseDataLinkOut, DataLinkOutPin>());
    PinFactory::add<core::BaseDataLinkInOut>(create<core::BaseDataLinkInOut, DataLinkInOutPin>());
    PinFactory::add<core::BaseDataOut>(create<core::BaseDataOut, DataOutPin>());
    PinFactory::add<core::BaseSignalOut>(create<core::BaseSignalOut, SignalOutPin>());
    PinFactory::add<core::BaseLocalTask>(create<core::BaseLocalTask, DataTaskPinGui>());
    PinFactory::add<core::BaseDataListInput>(create<core::BaseDataListInput, DataListInputPin>());
}

}
