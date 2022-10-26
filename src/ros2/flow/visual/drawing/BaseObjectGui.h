#pragma once

#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/DataNode.h>

#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/drawing/PinGui.h>
#include <ros2/flow/visual/WidgetFactory.h>
#include <imgui_node_editor_internal.h>

namespace ros2::flow::visual {

class BaseObjectGui : public BaseNodeGui {
public:
    BaseObjectGui(flow::BaseObject * node)
    : m_object(node) {}

    void draw(FlowView * fw) override {
        auto size = ed::GetNodeSize(m_ID);

        auto alpha = fw->getAlpha();
//        ed::PushStyleColor(ed::StyleColor_NodeBg, Color);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        ed::BeginNode(m_ID);

        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - ImGui::CalcTextSize(m_object->getClassName().c_str()).x * 0.5 - 10);
        ImGui::TextUnformatted(m_object->getClassName().c_str());

        if (! m_object->getTemplateName().empty()) {
            std::string templateName = "<" + m_object->getTemplateName() + ">";
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - ImGui::CalcTextSize(templateName.c_str()).x * 0.5 - 10);
            ImGui::TextUnformatted(templateName.c_str());
        }

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(size.x - ed::GetStyle().NodePadding.x - ed::GetStyle().NodePadding.z, 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Spacing();

        auto pos = ImGui::GetCursorPos();

        float sz_txt;

        for (auto it=m_object->getDataFields().cbegin();it!=m_object->getDataFields().cend();it++) {
            BaseData * data = *it;


            if ( data->hasOption(DataOption::IN)) {
                auto data_input = data->internalData().get_or_create<DataPinGuiInput>(data);
                data_input->draw(fw);
                ImGui::SameLine();
            } else ImGui::SetCursorPosX(pos.x + 30);

            float calc = ImGui::CalcTextSize(data->getName().c_str()).x;
            sz_txt = std::max(sz_txt,calc);

//            ImGui::SetCursorPosX(pos.x + 30 - calc);
            ImGui::Text(data->getName().c_str());

            if ( data->hasOption(DataOption::OUT)) {
                ImGui::SameLine();
                ImGui::SetCursorPosX(pos.x + size.x - 40);
                auto data_output = data->internalData().get_or_create<DataPinGuiOutput>(data);
                data_output->draw(fw);
            }
        }

        ImGui::SetCursorPos(pos);
        ImGui::Dummy(ImVec2(sz_txt+60,1));

        ed::EndNode();

        ImGui::PopStyleVar();
    }

    flow::BaseNode * getNode() override { return m_object; }

    void validateConnections(FlowView * fw) {

    }

private:
    flow::BaseObject * m_object;
};

}

