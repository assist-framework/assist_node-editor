#include <ros2/flow/visual/drawing/PinGui.h>

namespace ros2::flow::visual {


bool DataNodeLinkIn::canConnect(GuiPinData * p) {
    return dynamic_cast<TaskPinGuiOutput*>(p);
}

bool DataNodeLinkOut::canConnect(GuiPinData * p) {
    return dynamic_cast<TaskPinGuiInput*>(p);
}

bool TaskPinGuiInput::canConnect(GuiPinData * p) {
    return dynamic_cast<DataNodeLinkOut*>(p);
}

bool TaskPinGuiOutput::canConnect(GuiPinData * p) {
    return dynamic_cast<DataNodeLinkIn*>(p);
}

}

