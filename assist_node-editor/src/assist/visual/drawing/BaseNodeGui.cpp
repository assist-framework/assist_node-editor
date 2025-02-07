#include <assist/visual/node-editor.h>

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/nodes/DataNode.h>

namespace assist::visual {

bool BaseNodeGui::isGrouped(const std::string & cid) {
    auto n = getNode().lock();
    if (!n) return false;
    if (n->getGroupId() == 0) return false;

    auto group = core::Context::getRootContext()->getGroup(n->getGroupId());
    if (group == NULL) return false;
    GroupNodeGui::SPtr group_gui = group->internalData().get<BaseNodeGui,GroupNodeGui>();
    if (!group_gui) return false;

    if (group_gui->isInContext(cid)) return true;

    return false;
}


BaseNodeGui::SPtr BaseNodeGui::get_or_create(core::BaseNode::SPtr node) {
    BaseNodeGui::SPtr gui = node->internalData().get<BaseNodeGui>();

    if (! gui) {
        if (auto n = std::dynamic_pointer_cast<core::BaseDataNode>(node)) {
            gui = DataNodeGui::SPtr(new DataNodeGui(n));
            if (gui) node->internalData().set<BaseNodeGui>(gui);
        } else if (auto n = std::dynamic_pointer_cast<core::TaskNode>(node)) {
            gui = NodeTaskGui::SPtr(new NodeTaskGui(n));
            if (gui) node->internalData().set<BaseNodeGui>(gui);
        } else if (core::GroupNode::SPtr g = std::dynamic_pointer_cast<core::GroupNode>(node)) {
            gui = GroupNodeGui::SPtr(new GroupNodeGui(g));
            if (gui) node->internalData().set<BaseNodeGui>(gui);
        } else {
            return NULL;
        }
    }

    return gui;
}

}

