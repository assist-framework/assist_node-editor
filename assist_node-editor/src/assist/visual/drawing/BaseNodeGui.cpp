#include "BaseNodeGui.h"

#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

void BaseNodeGui::draw(NodeView * fw) {
    if (getGroup()) {
        GroupNodeGui* group = NodeEditor::getContext()->getGroup(getGroup());
        if (group) group->addChild(this); // draw later from group
    } else {
        do_draw(fw);
    }
}

float BaseNodeGui::doDrawHeader(float size, const char * name, const char * subname) {
    double name_size = ImGui::CalcTextSize(name).x;
    double subname_size = ImGui::CalcTextSize(subname).x;

    float px = ImGui::GetCursorPosX();

    if(auto * expandable = dynamic_cast<ExpandableNodeGui*>(this)) {
        ImGui::PushID(expandable->getParam("expanded"));
        if (expandable->isExpanded()) {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Down)) expandable->shrink();
        } else {
            if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right)) expandable->expand();
        }
        ImGui::PopID();

        ImGui::SameLine();
    }

    ImGui::SetCursorPosX(px + (size - name_size) * 0.5);
    ImGui::TextUnformatted(name);

    if(subname_size > 0) {
        ImGui::SetCursorPosX(px + (size - subname_size) * 0.5);
        ImGui::TextUnformatted(subname);
    }

    return std::max(name_size,subname_size);
}

void BaseNodeGui::dragAction(NodeView * fw) {
    auto prev_pos = getPosition(fw->getContextId());
    auto pos = ed::GetNodePosition(getId());
    
    translate(fw->getContextId(), Vec2d(pos.x,pos.y) - prev_pos);
}

} // assist::visual
