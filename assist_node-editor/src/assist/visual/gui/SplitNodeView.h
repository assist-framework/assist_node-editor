#pragma once

#include <assist/visual/gui/NodeView.h>

namespace assist::visual {

/// Two coordinated projections of the same Assist context. Each pane owns its
/// own imgui-node-editor context, while both consume the same model and the same
/// persistent GUI InternalData.
class SplitNodeView : public BaseCustomGUI {
public:
    static const char* getDescription() {
        return "Inspect data dependencies and task/signal execution in separate node canvases.";
    }

    SplitNodeView() {
        m_dataView.setProjection(GraphProjection::DataFlow);
        m_taskView.setProjection(GraphProjection::TaskFlow);
        m_dataView.d_menu_width.setValue(0.0);
        m_taskView.d_menu_width.setValue(0.0);
    }

protected:
    void draw(MainWindow* window) override {
        core::ContainerContext* context = m_dataView.getContext();
        if (m_taskView.getContext() != context)
            m_taskView.setContext(context);

        float available = ImGui::GetContentRegionAvail().x;
        float leftWidth = std::max(120.0f, (available - 6.0f) * 0.5f);

        ImGui::BeginChild("DataGraphPane", ImVec2(leftWidth, 0), true);
        ImGui::TextUnformatted("Data dependencies");
        ImGui::Separator();
        ImGui::PushID("DataGraph");
        m_dataView.draw(window);
        ImGui::PopID();
        ImGui::EndChild();

        ImGui::SameLine();

        ImGui::BeginChild("TaskGraphPane", ImVec2(0, 0), true);
        ImGui::TextUnformatted("Tasks and signals");
        ImGui::Separator();
        ImGui::PushID("TaskGraph");
        m_taskView.draw(window);
        ImGui::PopID();
        ImGui::EndChild();
    }

private:
    NodeView m_dataView;
    NodeView m_taskView;
};

} // namespace assist::visual
