#include <external_imgui-node-editor.h>

#include <ros2/flow/Node.h>
#include <ros2/flow/visual/FlowView.h>

#include <ros2/flow/visual/drawing/PinGuiData.h>
#include <ros2/flow/visual/drawing/DataLinkGui.h>

namespace ros2::flow::visual {

PinGuiData * PinGuiData::getGuiData(flow::BaseDataLink * datalink) {
    auto data = datalink->getInternalData<PinGuiData>();
    if (data) return data.get();


    std::shared_ptr<DataLinkGui> res(new DataLinkGui(datalink));
    datalink->setInternalData<DataLinkGui>(res);
    return res.get();
}

}

