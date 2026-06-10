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


static NodePinGui * external_input_pin(core::InputProxy * in) {
    return new ProxyInputPin(in);
}

static NodePinGui * external_output_pin(core::OutputProxy * out) {
    return new ProxyOutputPin(out);
}

static NodePinGui * external_link_input_multiplexor(core::BaseMultiplexorLinkInputAccessor * in) {
   return new MultiplexLinkPinInput(in);
}

static NodePinGui * external_signal_input_multiplexor(core::BaseMultiplexorSignalInputAccessor * in) {
   return new MultiplexSignalPinInput(in);
}

static NodePinGui * external_link_output_multiplexor(core::BaseMultiplexorLinkOutputAccessor * out) {
   return new MultiplexLinkPinOutput(out);
}

static NodePinGui * external_signal_output_multiplexor(core::BaseMultiplexorSignalOutputAccessor * out) {
   return new MultiplexSignalPinOutput(out);
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    PinFactory::add<core::BaseConnectableParam>(&add_pin<core::BaseConnectableParam,ParamsNodePin,false>);
    PinFactory::add<core::BaseDataNode>(&add_pin<core::BaseDataNode,DataNodePin,true>);
    PinFactory::add<core::BaseDataLinkIn>(&add_pin<core::BaseDataLinkIn, DataLinkInPin,true>);
    PinFactory::add<core::BaseDataLinkOut>(&add_pin<core::BaseDataLinkOut, DataLinkOutPin,true>);
    PinFactory::add<core::BaseDataLinkInOut>(&add_pin<core::BaseDataLinkInOut, DataLinkInOutPin,true>);
    PinFactory::add<core::BaseDataIn>(&add_pin<core::BaseDataIn, DataInPin,true>);
    PinFactory::add<core::BaseDataOut>(&add_pin<core::BaseDataOut, DataOutPin,true>);
    PinFactory::add<core::BaseSignalOut>(&add_pin<core::BaseSignalOut, SignalOutPin,true>);
    PinFactory::add<core::BaseLocalTask>(&add_pin<core::BaseLocalTask, TaskPinGui,true>);
    PinFactory::add<core::TaskInput_BaseConnectable>(&add_pin<core::TaskInput_BaseConnectable, SignalInPin, true>);
    PinFactory::add<core::BaseDataListInput>(&add_pin<core::BaseDataListInput, DataListInputPin,true>);
    PinFactory::add<core::BaseDataListOutput>(&add_pin<core::BaseDataListOutput, DataListOutputPin,true>);
    PinFactory::add<core::InputProxy>(&external_input_pin);
    PinFactory::add<core::OutputProxy>(&external_output_pin);
    PinFactory::add<core::BaseMultiplexorLinkInputAccessor>(&external_link_input_multiplexor);
    PinFactory::add<core::BaseMultiplexorLinkOutputAccessor>(&external_link_output_multiplexor);
    PinFactory::add<core::BaseMultiplexorSignalInputAccessor>(&external_signal_input_multiplexor);
    PinFactory::add<core::BaseMultiplexorSignalOutputAccessor>(&external_signal_output_multiplexor);

    // PinFactory::add<core::TaskNode>(&add_task_node_pin);
}

}
