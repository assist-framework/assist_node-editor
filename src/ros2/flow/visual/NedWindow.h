#pragma once

#include <memory>
#include <ros2/flow/visual/ImGuiWindow.h>
#include <ros2/flow/Context.h>
#include <ros2/flow/visual/FlowView.h>

namespace ros2::flow::visual {

class NedMainWindow : public ImGuiMainWindow {
public:

    NedMainWindow(Context * fc);

    virtual ~NedMainWindow();

    void imgui_frame();

private:
    FlowView * m_view;

};

}

