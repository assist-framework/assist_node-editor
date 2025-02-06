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

}

