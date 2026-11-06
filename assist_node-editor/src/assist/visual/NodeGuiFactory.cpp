#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/EditorFrameGraph.h>
#include <assist/visual/NodeEditor.h>
//#include <assist/core/data/Data.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/drawing/BlockNodeGui.h>
#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/nodes/GroupNode.h>
#include <assist/core/model/Base.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/DataView.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/drawing/ExportedPins.h>
#include <assist/core/model/links/Interface.h>

namespace assist::visual {

    namespace {
        thread_local EditorFrameGraph* activeFrameGraph = nullptr;
        thread_local BaseNodeViewer* activeViewer = nullptr;
        thread_local GraphProjection activeProjection = GraphProjection::Mixed;
    }

    void NodeEditor::setActiveFrameGraph(EditorFrameGraph* graph) {
        activeFrameGraph = graph;
    }

    EditorFrameGraph* NodeEditor::getActiveFrameGraph() {
        return activeFrameGraph;
    }

    void NodeEditor::setActiveViewer(BaseNodeViewer* viewer) { activeViewer = viewer; }
    BaseNodeViewer* NodeEditor::getActiveViewer() { return activeViewer; }

    void NodeEditor::setActiveProjection(GraphProjection projection) {
        activeProjection = projection;
    }

    GraphProjection NodeEditor::getActiveProjection() {
        return activeProjection;
    }

    BaseNodeGui* NodeEditor::findResolvedGui(core::BaseNode* node) {
        return activeFrameGraph ? activeFrameGraph->findGui(node) : nullptr;
    }

    NodePinGui* NodeEditor::findResolvedPin(core::InternalDataOwner* owner) {
        return activeFrameGraph ? activeFrameGraph->findPin(owner) : nullptr;
    }

    FrameNode* NodeEditor::findResolvedNode(core::BaseNode* node) {
        return activeFrameGraph ? activeFrameGraph->findNode(node) : nullptr;
    }

    bool NodeEditor::accepts(NodePinGui* pin) {
        if (!activeFrameGraph || activeProjection == GraphProjection::Mixed)
            return true;
        FramePin* framePin = activeFrameGraph->findPin(pin);
        return framePin && EditorFrameGraph::accepts(activeProjection, framePin->domain);
    }

    static BaseNodeGui * create_node(core::BaseNode * node) {
        return new GeneralNodeGui(node);
    }

    static BaseNodeGui * create_data_node(core::BaseDataNode * node) {
        return new DataNodeGui(node);
    }

    static BaseNodeGui * create_task_node(core::TaskNode * node) {
        return new NodeTaskGui(node);
    }

    static BaseNodeGui * create_simple_task_node(core::SimpleTaskNode * node) {
        return new NodeTaskGui(node);
    }

    static BaseNodeGui * create_block_node(core::BlockNode * node) {
        return new BlockNodeGui(node);
    }

    static BaseNodeGui * create_group_node(core::GroupNode * node) {
        return new GroupNodeGui(node);
    }





    template<typename Model_t, typename Pin_t, bool visible>
    static NodePinGui * add_pin(Model_t * model) {
        Pin_t * pin = new Pin_t(model);
        pin->setVisible(visible);
        return pin;
    }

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


    // Use a single portable library-load initializer, with the original
    // registration content inline. This works on MSVC, GCC and Apple Clang.
    static const bool initPlugin = []() {
        NodeGuiFactory::add<core::BaseNode>(&create_node);
        NodeGuiFactory::add<core::BaseDataNode>(&create_data_node);
        NodeGuiFactory::add<core::TaskNode>(&create_task_node);
        NodeGuiFactory::add<core::SimpleTaskNode>(&create_simple_task_node);
        NodeGuiFactory::add<core::BlockNode>(&create_block_node);
        NodeGuiFactory::add<core::GroupNode>(&create_group_node);


        PinFactory::add<core::BaseDataInterface>(&add_pin<core::BaseDataInterface,InterfaceNodePin,true>);
        PinFactory::add<core::BaseConnectableParam>(&add_pin<core::BaseConnectableParam,ParamsNodePin,false>);
        PinFactory::add<core::BaseDataNode>(&add_pin<core::BaseDataNode,DataNodePin,true>);
        PinFactory::add<core::DataView>(&add_pin<core::DataView,DataViewPin,true>);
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
        return true;
    }();
}
