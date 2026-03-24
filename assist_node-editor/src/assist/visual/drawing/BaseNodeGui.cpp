#include "BaseNodeGui.h"

#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

float BaseNodeGui::doDrawHeader(float size, const char * name, const char * subname) {
    double name_size = ImGui::CalcTextSize(name).x;
    double subname_size = ImGui::CalcTextSize(subname).x;

    
    float px = ImGui::GetCursorPosX();

    float extra_space = 0;
    if(auto * expandable = dynamic_cast<ExpandableNodeGui*>(this)) {
        ImGui::PushID(expandable->getParam("expanded"));
        if (expandable->isExpanded()) {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Down)) expandable->shrink();
        } else {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right)) expandable->expand();
        }
        ImGui::PopID();

        ImGui::SameLine();
        extra_space += PIN_ICON_SIZE;
    }

    ImGui::SetCursorPosX(px + extra_space + (size - name_size) * 0.5);
    ImGui::TextUnformatted(name);

    if(subname_size > 0) {
        ImGui::SetCursorPosX(px + extra_space + (size - subname_size) * 0.5);
        ImGui::TextUnformatted(subname);
    }

    return std::max(name_size,subname_size) + extra_space;
}

void BaseNodeGui::dragAction(NodeView * /*fw*/, Vec2d displacement) {
    translate(displacement);
}

} // assist::visual
