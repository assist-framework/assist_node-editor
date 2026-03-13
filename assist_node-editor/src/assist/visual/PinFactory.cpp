#include "assist/core/model/Base.h"
#include "assist/core/model/BaseData.h"
#include "assist/core/model/BaseLinks.h"
#include "assist/core/model/links/Signals.h"
#include "assist/core/model/nodes/BlockNode.h"
#include "assist/core/model/nodes/BaseNode.h"
#include "assist/visual/drawing/NodePinGui.h"
#include <assist/visual/PinFactory.h>
#include <assist/visual/drawing/ExportedPins.h>

namespace assist::visual {

template<typename Model_t, typename Pin_t, bool visible>
static NodePinGui * add_pin(Model_t * model) {
    Pin_t * pin = new Pin_t(model);
    pin->setVisible(visible);
    return pin;

//    Factory::add<Model_t>([is_visible](Model_t* o) -> NodePinGui::SPtr {
//        NodePinGui::SPtr res = o->internalData().template get<NodePinGui>();
//        if(!res) {
//            res = NodePinGui::SPtr(new Pin_t(o));
//            o->internalData().template set<NodePinGui>(res);
//            res->visibility = is_visible;
//        }

//        return res;
//    });
}

// static NodePinGui * add_task_node_pin(core::TaskNode * ) {
//     //return NULL but no print error for entries
//     return NULL;
// }


static NodePinGui * external_input_pin(core::BaseConnectable::InputProxy * in) {
    return new ExportedPinInput(in);
}

static NodePinGui * external_output_pin(core::BaseConnectable::OutputProxy * out) {
    return new ExportedPinOutput(out);
}


//static NodePinGui * external_link_input_multiplexor(core::BaseMultiplexorLinkInputAccessor * in) {
//    return new TMultiplexPinLinkInput(in);
//}

//static NodePinGui * external_signal_input_multiplexor(core::BaseMultiplexorSignalInputAccessor * in) {
//    return new TMultiplexPinSignalInput(in);
//}

//static NodePinGui * external_link_output_multiplexor(core::BaseMultiplexorLinkOutputAccessor * out) {
//    return new TMultiplexPinLinkOutput(out);
//}

//static NodePinGui * external_signal_output_multiplexor(core::BaseMultiplexorSignalOutputAccessor * out) {
//    return new TMultiplexPinSignalOutput(out);
//}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    PinFactory::add<core::BaseConnectableParam>(&add_pin<core::BaseConnectableParam,ParamsNodePin,false>);
    PinFactory::add<core::BaseDataNode>(&add_pin<core::BaseDataNode,DataNodePin,true>);
    PinFactory::add<core::BaseDataLinkIn>(&add_pin<core::BaseDataLinkIn, DataLinkInPin,true>);
    PinFactory::add<core::BaseDataLinkOut>(&add_pin<core::BaseDataLinkOut, DataLinkOutPin,true>);
    PinFactory::add<core::BaseDataLinkInOut>(&add_pin<core::BaseDataLinkInOut, DataLinkInOutPin,true>);
    PinFactory::add<core::BaseDataOut>(&add_pin<core::BaseDataOut, DataOutPin,true>);
    PinFactory::add<core::BaseSignalOut>(&add_pin<core::BaseSignalOut, SignalOutPin,true>);
    PinFactory::add<core::BaseLocalTask>(&add_pin<core::BaseLocalTask, DataTaskPinGui,true>);
    PinFactory::add<core::TaskInput_BaseConnectable>(&add_pin<core::TaskInput_BaseConnectable, SignalInPin, true>);
    PinFactory::add<core::BaseDataListInput>(&add_pin<core::BaseDataListInput, DataListInputPin,true>);
    PinFactory::add<core::BaseConnectable::InputProxy>(&external_input_pin);
    PinFactory::add<core::BaseConnectable::OutputProxy>(&external_output_pin);
//    PinFactory::add<core::BaseMultiplexorLinkInputAccessor>(&external_link_input_multiplexor);
//    PinFactory::add<core::BaseMultiplexorLinkOutputAccessor>(&external_link_output_multiplexor);
//    PinFactory::add<core::BaseMultiplexorSignalInputAccessor>(&external_signal_input_multiplexor);
//    PinFactory::add<core::BaseMultiplexorSignalOutputAccessor>(&external_signal_output_multiplexor);

    // PinFactory::add<core::TaskNode>(&add_task_node_pin);
}

}
