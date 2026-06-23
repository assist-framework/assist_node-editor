#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <queue>
#include <stack>

namespace assist::visual {

double NodeEditor::drawPins(BaseNodeViewer* fw,Iterable<NodePinGui> pins,float width) {
    float sz_in    = 0.f;
    float sz_out   = 0.f;
    float sz_inout = 0.f;
    float sz_task  = 0.f;

    std::vector<NodePinGui*> inouts;
    std::vector<NodePinGui*> ins;
    std::vector<NodePinGui*> outs;
    std::vector<NodePinGui*> tasks;

    /// CLASSIFICATION

    for (auto* pin : pins) {
        if (!pin || !pin->isVisible())
            continue;

        switch (pin->getPinType()) {
            case NodePinGui::PIN_INOUT:
                inouts.push_back(pin);
                break;

            case NodePinGui::PIN_INPUT:
                ins.push_back(pin);
                break;

            case NodePinGui::PIN_OUTPUT:
                outs.push_back(pin);
                break;

            case NodePinGui::PIN_TASK:
                tasks.push_back(pin);
                break;
        }
    }

    /// INOUT
    if (!inouts.empty()) {
        ImGui::Dummy(ImVec2(0,0));

        for (auto* pin : inouts) {
            sz_inout = std::max(sz_inout,pin->draw(fw, width));
        }
    }

    /// INPUT / OUTPUT
    if (!ins.empty() || !outs.empty()) {
        double pos_y = ImGui::GetCursorPosY();

        ImGui::Dummy(ImVec2(0,0));

        /// INPUTS
        for (auto* pin : ins) {
            sz_in = std::max(sz_in,pin->draw(fw, width));
        }

        double pos_y_in = ImGui::GetCursorPosY();

        /// RESET Y
        ImGui::SetCursorPosY(pos_y);
        ImGui::Dummy(ImVec2(0,0));

        /// OUTPUTS
        for (auto* pin : outs) {
            sz_out = std::max(sz_out,pin->draw(fw, width));
        }

        double pos_y_out = ImGui::GetCursorPosY();

        /// FINAL Y
        ImGui::SetCursorPosY(std::max(pos_y_in, pos_y_out));
        ImGui::Dummy(ImVec2(0,0));
    }

    /// TASKS

    if (!tasks.empty()) {
        ImGui::GetWindowDrawList()->AddRectFilled(
                    ImGui::GetCursorScreenPos(),
                    ImGui::GetCursorScreenPos() + ImVec2(width - size_padding_x(), 0),
                    ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Dummy(ImVec2(0,0));

        for (auto* pin : tasks) {
            sz_task = std::max(sz_task,pin->draw(fw, width));
        }
    }

    return std::max({sz_in + sz_out + 100.f,sz_inout,sz_task});
}

}
