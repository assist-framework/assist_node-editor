#include <external_imgui-node-editor.h>

#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/visual/FlowView.h>

#include <ros2/flow/visual/drawing/PinGui.h>

namespace ros2::flow::visual {

PinGui * PinGui::getGuiData(flow::BaseDataLink * datalink) {
    auto data = datalink->internalData().get<PinGui>();
    if (data) return data.get();


    std::shared_ptr<PinGui> res(new PinGui(datalink));
    datalink->internalData().set<PinGui>(res);
    return res.get();
}

}

