#include <assist/visual/node-editor.h>

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/DataNode.h>

namespace assist::visual {

BaseNodeGui::SPtr BaseNodeGui::get_or_create(core::BaseNode::SPtr node) {
    BaseNodeGui::SPtr gui = node->internalData().get<BaseNodeGui>();

    if (! gui) {
        if (auto n = std::dynamic_pointer_cast<core::BaseDataNode>(node)) {
            gui = DataNodeGui::SPtr(new DataNodeGui(n));
            if (gui) node->internalData().set<BaseNodeGui>(gui);
        } else if (auto n = std::dynamic_pointer_cast<core::TaskNode>(node)) {
            gui = NodeTaskGui::SPtr(new NodeTaskGui(n));
            if (gui) node->internalData().set<BaseNodeGui>(gui);
        } else if (auto n = std::dynamic_pointer_cast<core::GroupNode>(node)) {
            gui = GroupNodeGui::SPtr(new GroupNodeGui(n));
            if (gui) node->internalData().set<BaseNodeGui>(gui);
        } else {
            return NULL;
        }
    }

    return gui;
}

}

