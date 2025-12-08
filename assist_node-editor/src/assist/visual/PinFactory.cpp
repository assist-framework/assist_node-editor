#include "assist/core/model/Base.h"
#include "assist/core/model/BaseData.h"
#include "assist/core/model/BaseLinks.h"
#include "assist/core/model/links/Signals.h"
#include "assist/core/model/nodes/BlockNode.h"
#include "assist/core/model/nodes/BaseNode.h"
#include "assist/visual/drawing/NodePinGui.h"
#include <assist/visual/PinFactory.h>

namespace assist::visual {



static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    PinFactory::add<core::BaseDataNode, DataNodePin>();
    PinFactory::add<core::BaseDataLinkIn, DataLinkInPin>();
    PinFactory::add<core::BaseDataLinkOut, DataLinkOutPin>();
    PinFactory::add<core::BaseDataLinkInOut, DataLinkInOutPin>();
    PinFactory::add<core::BaseDataOut, DataOutPin>();
    PinFactory::add<core::BaseSignalOut, SignalOutPin>();
    PinFactory::add<core::BaseLocalTask, DataTaskPinGui>();
    PinFactory::add<core::BaseDataListInput, DataListInputPin>();
    PinFactory::add<core::BlockNode::BlockInput, BlockInputPin>();
    PinFactory::add<core::BlockNode::BlockOutput, BlockOutputPin>();
}

}
