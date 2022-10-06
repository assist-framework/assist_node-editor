#include <external_imgui-node-editor.h>

#include <ros2/flow/Node.h>
#include <ros2/flow/TaskNode.h>
#include <ros2/flow/visual/FlowView.h>

#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/drawing/NodeTaskGui.h>
#include <ros2/flow/visual/drawing/NodeGuiData.h>

namespace ros2::flow::visual {

BaseNodeGui * BaseNodeGui::getGuiData(flow::Node * node) {
    if (TaskNode* tn = dynamic_cast<TaskNode*>(node)) {
        auto data = node->getInternalData<NodeTaskGui>();
        if (data) return data.get();

        std::shared_ptr<NodeTaskGui> res(new NodeTaskGui(tn));
        node->setInternalData<NodeTaskGui>(res);
        return res.get();
    } else if (BaseDataNode * dn = dynamic_cast<BaseDataNode*>(node)) {
        auto data = node->getInternalData<NodeDataGui>();
        if (data) return data.get();

        std::shared_ptr<NodeDataGui> res(new NodeDataGui(dn));
        node->setInternalData<NodeDataGui>(res);
        return res.get();
    }

    return NULL;
}

}

