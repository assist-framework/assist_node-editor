#pragma once

#include <external_imgui-node-editor.h>

#include <ros2/flow/Node.h>
#include <ros2/flow/visual/FlowView.h>

#include <ros2/flow/Links.h>

namespace ros2::flow::visual {

class PinGuiData : public flow::InternalDataContainer::InternalData {
public:

    virtual void draw_pin_in(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) = 0;

    virtual void draw_pin_out(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) = 0;

    static PinGuiData * getGuiData(flow::BaseDataLink * node);
};

}

