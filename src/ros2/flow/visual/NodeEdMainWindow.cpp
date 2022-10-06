#include <GL/glew.h>

#include <ros2/flow/visual/NodeEdMainWindow.h>

namespace ros2::flow::visual {

void NodeEdMainWindow::imgui_frame() {
    ImGuiIO& io = ImGui::GetIO();

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::Begin("Content", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus);


    ImGui::Text("FPS: %.2f (%.2gms)", io.Framerate, io.Framerate ? 1000.0f / io.Framerate : 0.0f);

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
