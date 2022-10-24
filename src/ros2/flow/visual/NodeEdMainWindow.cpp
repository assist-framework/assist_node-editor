#include <GL/glew.h>

#include <ros2/flow/visual/NodeEdMainWindow.h>

namespace ros2::flow::visual {

void NodeEdMainWindow::imgui_frame() {
    m_view->frame();




}

NodeEdMainWindow::NodeEdMainWindow(Context * ctx) {
    m_view = new FlowView(this, ctx);
}

NodeEdMainWindow::NodeEdMainWindow(FlowView * v) {
    m_view = v;
}


NodeEdMainWindow::~NodeEdMainWindow() {
//    delete m_view;
}


}
