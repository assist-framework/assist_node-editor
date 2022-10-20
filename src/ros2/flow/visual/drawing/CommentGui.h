#pragma once

#include <external_imgui-node-editor.h>

#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/DataNode.h>

#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/drawing/PinGui.h>
#include <ros2/flow/visual/WidgetFactory.h>

namespace ros2::flow::visual {

class CommentGui : public BaseNodeGui {
public:

    std::string getName() override { return "Copmment" ; }

    void draw(FlowView * /*fw*/) override {
        const float commentAlpha = 0.75f;

        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, commentAlpha);
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImColor(255, 255, 255, 64));
        ed::PushStyleColor(ed::StyleColor_NodeBorder, ImColor(255, 255, 255, 64));

        ed::BeginNode(getId());
        ImGui::PushID(getId().AsPointer());
//        ImGui::BeginVertical("content");
//        ImGui::BeginHorizontal("horizontal");
//        ImGui::Spring(1);
        ImGui::TextUnformatted(getName().c_str());
//        ImGui::Spring(1);
//        ImGui::EndHorizontal();
        ed::Group(Size);
//        ImGui::Dummy(Size);
//        ImGui::EndVertical();
        ImGui::PopID();
        ed::EndNode();

        ed::PopStyleColor(2);
        ImGui::PopStyleVar();

//        if (ed::BeginGroupHint(getId()))
//        {
//            //auto alpha   = static_cast<int>(commentAlpha * ImGui::GetStyle().Alpha * 255);
//            auto bgAlpha = static_cast<int>(ImGui::GetStyle().Alpha * 255);

//            //ImGui::PushStyleVar(ImGuiStyleVar_Alpha, commentAlpha * ImGui::GetStyle().Alpha);

//            auto min = ed::GetGroupMin();
//            //auto max = ed::GetGroupMax();

//            ImGui::SetCursorScreenPos(min - ImVec2(-8, ImGui::GetTextLineHeightWithSpacing() + 4));
//            ImGui::BeginGroup();
//            ImGui::TextUnformatted(getName().c_str());
//            ImGui::EndGroup();

//            auto drawList = ed::GetHintBackgroundDrawList();

//            auto hintBounds      = ImGui_GetItemRect();
//            auto hintFrameBounds = ImRect_Expanded(hintBounds, 8, 4);

//            drawList->AddRectFilled(
//                hintFrameBounds.GetTL(),
//                hintFrameBounds.GetBR(),
//                IM_COL32(255, 255, 255, 64 * bgAlpha / 255), 4.0f);

//            drawList->AddRect(
//                hintFrameBounds.GetTL(),
//                hintFrameBounds.GetBR(),
//                IM_COL32(255, 255, 255, 128 * bgAlpha / 255), 4.0f);

//            //ImGui::PopStyleVar();
//        }
//        ed::EndGroupHint();
    }

    flow::BaseNode * getNode() override { return NULL; }

    void validateConnections(ConnectionsList & ) {}


    void move(const Vector2 & p) {
//        ed::SetNodePosition(getId(), ImVec2(p[0],p[1]));
    }

    void resize(const Vector2 & p) {

    }

    void dragAction() override {}

    void resizeAction() override {}

private:
    ImColor Color;
    ImVec2 Size;
};

}

