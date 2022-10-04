#include <GL/glew.h>

#include <ros2/flow/visual/NedWindow.h>

namespace ros2::flow::visual {

void NedMainWindow::imgui_frame() {
    m_view->frame();
}

NedMainWindow::NedMainWindow(Context * fc) {
    m_view = new FlowView(fc);
}

NedMainWindow::~NedMainWindow() {
    delete m_view;
}


}
