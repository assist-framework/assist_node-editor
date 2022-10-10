#include <external_imgui-node-editor.h>

#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/visual/FlowView.h>

#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/drawing/NodeTaskGui.h>
#include <ros2/flow/visual/drawing/DataNodeGui.h>

namespace ros2::flow::visual {

BaseNodeGui * BaseNodeGui::getGuiData(flow::BaseNode * node) {
    if (TaskNode* tn = dynamic_cast<TaskNode*>(node)) {
        auto data = node->internalData().get<NodeTaskGui>();
        if (data) return data.get();

        std::shared_ptr<NodeTaskGui> res(new NodeTaskGui(tn));
        node->internalData().set<NodeTaskGui>(res);
        return res.get();
    } else if (BaseDataNode * dn = dynamic_cast<BaseDataNode*>(node)) {
        auto data = node->internalData().get<DataNodeGui>();
        if (data) return data.get();

        std::shared_ptr<DataNodeGui> res(new DataNodeGui(dn));
        node->internalData().set<DataNodeGui>(res);
        return res.get();
    }

    return NULL;
}

}

