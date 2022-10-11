#include <external_imgui-node-editor.h>

#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/visual/FlowView.h>

#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/drawing/NodeTaskGui.h>
#include <ros2/flow/visual/drawing/DataNodeGui.h>

namespace ros2::flow::visual {

BaseNodeGui * BaseNodeGui::getGuiData(flow::BaseNode * node) {
    auto data = node->internalData().get<BaseNodeGui>();
    if (data) return data;

    if (TaskNode* tn = dynamic_cast<TaskNode*>(node)) {
        NodeTaskGui * res = new NodeTaskGui(tn);
        node->internalData().set<BaseNodeGui>(res);
        return res;
    } else if (BaseDataNode * dn = dynamic_cast<BaseDataNode*>(node)) {
        DataNodeGui * res = new DataNodeGui(dn);
        node->internalData().set<BaseNodeGui>(res);
        return res;
    }

    return NULL;
}

}

