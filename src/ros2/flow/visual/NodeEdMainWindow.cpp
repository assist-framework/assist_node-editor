#include <GL/glew.h>

#include <ros2/flow/visual/NodeEdMainWindow.h>

namespace ros2::flow::visual {

void NodeEdMainWindow::imgui_frame() {
    m_view->frame();
}

NodeEdMainWindow::NodeEdMainWindow(Context * ctx)
: m_context(ctx) {}

bool NodeEdMainWindow::init() {
    if (! ImGuiMainWindow::init()) {
        std::cerr << "Cannot init imgui window" << std::endl;
        return false;
    }

    m_view = new FlowView(m_context);

    return true;
}

NodeEdMainWindow::~NodeEdMainWindow() {
    delete m_view;
}


}
