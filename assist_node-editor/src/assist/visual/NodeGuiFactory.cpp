#include <assist/visual/NodeGuiFactory.h>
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

#include <assist/visual/BlockPositionFactory.h>

namespace assist::visual {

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

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        NodeGuiFactory::add<core::BaseNode>(&create_node);
        NodeGuiFactory::add<core::BaseDataNode>(&create_data_node);
        NodeGuiFactory::add<core::TaskNode>(&create_task_node);
        NodeGuiFactory::add<core::SimpleTaskNode>(&create_simple_task_node);
        NodeGuiFactory::add<core::BlockNode>(&create_block_node);
        NodeGuiFactory::add<core::GroupNode>(&create_group_node);
    }
}
