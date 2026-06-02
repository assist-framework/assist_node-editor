#include "BaseNodeGui.h"

#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

// Vec2d BaseNodeGui::get_absolute_position() const {
//     auto pos = p_position.getValue();
//     auto current_context = getContext();

//     while(auto parent_context = dynamic_cast<core::BaseNodeContext*>(current_context)) {
//         if(auto gui = NodeEditor::toGui(parent_context)) {
//             pos += gui->p_position.getValue();
//             pos[1] += gui->getHeaderSize()[1];
//         }

//         current_context = current_context->getParent();
//     }

//     return pos;
// }

Vec2d BaseNodeGui::estimate_size_without_draw() {
    constexpr static float charWidth = 8.0f;
    constexpr static float lineHeight = 40.f;

    // =========================
    // HEADER
    // =========================
    const char* name = getName();
    size_t len = name ? strlen(name) : 4;


    float headerWidth  = len * charWidth;
    float headerHeight = 40.f;

    // =========================
    // SOCKET WIDTH ESTIMATION
    // =========================
    auto estimateTextWidth = [&](const char* txt)
    {
        if (!txt) return 40.f;
        size_t l = strlen(txt);
        return 10.f + l * charWidth; // padding + texte
    };

    float leftWidth = 0.f;
    float rightWidth = 0.f;

    int nbInputs = 0;
    int nbOutputs = 0;

    // INPUTS
    for (auto s : input_sockets()) {
        if (!s) continue;
        if (!s->isVisible()) continue;
        nbInputs++;

        leftWidth = std::max(leftWidth,
            estimateTextWidth(s->getName()));
    }

    // OUTPUTS
    for (auto s : output_sockets()) {
        if (!s) continue;
        if (!s->isVisible()) continue;
        nbOutputs++;

        rightWidth = std::max(rightWidth,
            estimateTextWidth(s->getName()));
    }

    // fallback minimum pour éviter collapse
    leftWidth  = std::max(leftWidth, 20.f);
    rightWidth = std::max(rightWidth, 20.f);

    // =========================
    // WIDTH (correct layout model)
    // =========================
    float centerMinWidth = 80.f;

    float width = std::max({
        headerWidth,
        leftWidth + centerMinWidth + rightWidth,
        120.f
    });

    // =========================
    // HEIGHT (shared rows)
    // =========================
    int maxPins = std::max(nbInputs, nbOutputs);


    float pinsHeight = maxPins * lineHeight;

    float height = headerHeight + pinsHeight + 10.f;
    height = std::max(height, 60.f);

    return Vec2d(width, height);
}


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

    ImGui::SetCursorPosX(px + extra_space + (size - extra_space - name_size) * 0.5);
    ImGui::TextUnformatted(name);

    if(subname_size > 0) {
        ImGui::SetCursorPosX(px + extra_space + (size - extra_space - subname_size) * 0.5);
        ImGui::TextUnformatted(subname);
    }

    return std::max(name_size,subname_size) + extra_space;
}

void BaseNodeGui::dragAction(NodeView * /*fw*/, Vec2d displacement) {
    translate(displacement);
}

} // assist::visual
