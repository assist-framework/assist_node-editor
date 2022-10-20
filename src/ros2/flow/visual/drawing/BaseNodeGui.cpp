#include <external_imgui-node-editor.h>

#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/visual/FlowView.h>

#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/drawing/NodeTaskGui.h>
#include <ros2/flow/visual/drawing/DataNodeGui.h>

namespace ros2::flow::visual {

BaseNodeGui * BaseNodeGui::getGuiNode(FlowView * fw, ros2::flow::BaseNode * node) {
    auto data = node->internalData().get_or_create<graphics::GraphicsObject>(node);
    BaseNodeGui * gui = reinterpret_cast<BaseNodeGui*>(data->getGraphics(fw));
    if (gui) return gui;

    if (TaskNode* tn = dynamic_cast<TaskNode*>(node)) {
        return data->createGraphics<NodeTaskGui>(fw,tn);
    } else if (BaseDataNode * dn = dynamic_cast<BaseDataNode*>(node)) {
        return data->createGraphics<DataNodeGui>(fw,dn);
    }

    return NULL;
}

}

