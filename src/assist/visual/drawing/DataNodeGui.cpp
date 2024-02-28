#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>

namespace assist::visual
{

Vec4f DataNodeGui::getColor(NodeView * fw) {
    if (m_setColor) return m_color;
    else return fw->p_data_color.getValue();
}

void DataNodeGui::drawHeader(NodeView * fw) {
    auto data = m_data.lock();
    if (!data) return;

    std::string fullName = data->getClassName();
    if (data->getTemplateName().size()) fullName += "<" + data->getTemplateName() + ">";
    std::string short_template_name = data->getClassName() + std::string("<...>");

    double name_size = ImGui::CalcTextSize(data->getName().c_str()).x;
    double class_template_size = ImGui::CalcTextSize(fullName.c_str()).x;
    double short_template_size = ImGui::CalcTextSize(short_template_name.c_str()).x;

    ContextParam & node_param = m_params[fw->getContextId()];
    ImVec2 posc(node_param.cursor_position[0],node_param.cursor_position[1]);

    ImGui::SetCursorPos(ImVec2(posc.x + node_param.size[0] * 0.5 - name_size * 0.5, posc.y));
    ImGui::TextUnformatted(data->getName().c_str());

    //text
    if (node_param.size[0]>=(class_template_size + 20)) {
        ImGui::SetCursorPos(ImVec2(posc.x+ node_param.size[0] * 0.5 - class_template_size * 0.5,posc.y + 15));
        ImGui::TextUnformatted(fullName.c_str());
    } else if(node_param.size[0]>=(short_template_size + 20)) {
        ImGui::SetCursorPos(ImVec2(posc.x + node_param.size[0] * 0.5 - short_template_size * 0.5, posc.y + 15));
        ImGui::TextUnformatted((data->getClassName() + std::string("<...>")).c_str());
    } else {
        ImGui::SetCursorPos(ImVec2(posc.x+ node_param.size[0] * 0.5 - 10, posc.y + 15));
        ImGui::TextUnformatted(std::string("...").c_str());
    }

    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
    ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    node_param.header_size = Vec2d(name_size,
                                   ImGui::GetCursorPos().y - node_param.cursor_position[1]);
}

void DataNodeGui::drawPins(NodeView * fw) {
    auto data = m_data.lock();
    if (!data) return;

    //pins
    PinIn::SPtr pin_in = data->internalData().get_or_create<PinIn>(this,this).lock();
    PinOut::SPtr pin_out = data->internalData().get_or_create<PinOut>(this,this).lock();
    ContextParam & node_param = m_params[fw->getContextId()];
    ImVec2 size(node_param.size[0],node_param.size[1]);

    bool valid = data->isValid();
    int valid_alpha = (valid) ? VALID_ALPHA*2 : INVALID_ALPHA*2;//why do we need to multi by 2 ?

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                               node_param.cursor_position[1]));

    pin_in->draw(fw,valid,valid_alpha);

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0] + node_param.size[0] - 25,
                               node_param.cursor_position[1]));

    pin_out->draw(fw,valid,valid_alpha);

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                               node_param.cursor_position[1] + node_param.header_size[1]));

    float sz_in = 0;
    double pos_y_in = ImGui::GetCursorPosY();
    for (auto it = data->getParams().cbegin(); it != data->getParams().cend(); it++) {
        core::BaseParameter::SPtr param = *it;
        if (param->hasFlag(core::BaseParameter::EXPORT_IN)) {
            ParamInPin::SPtr data_link = param->internalData().get_or_create<ParamInPin, ParamInPin>(param,this).lock(); //!SEG FAULT
            float calc = data_link->draw(fw, 0);
            sz_in = std::max(sz_in, calc);
        }
    }

    float sz_out = 0;
    ImGui::SetCursorPosY(pos_y_in);
    for (auto it = data->getParams().cbegin(); it != data->getParams().cend(); it++) {
        core::BaseParameter::SPtr param = *it;
        if (param->hasFlag(core::BaseParameter::EXPORT_OUT)) {
            ParamOutPin::SPtr data_link = param->internalData().get_or_create<ParamOutPin, ParamOutPin>(param,this).lock(); //!SEG FAULT
            float calc = data_link->draw(fw, size.x);
            sz_out = std::max(sz_out, calc);
        }
    }

    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
    ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    node_param.pin_size = Vec2d(60,
                                ImGui::GetCursorPos().y - node_param.header_size[1] - node_param.cursor_position[1]);
}

WidgetData::SPtr DataNodeGui::getWidget() {
    auto data = m_data.lock();
    if (!data) return NULL;

    WidgetData::SPtr widget = data->internalData().get<WidgetData>().lock();
    if (widget==NULL) {
        widget = WidgetFactory::getFactory()->create(data);
        if (widget == NULL) return NULL;
        data->internalData().set<WidgetData>(widget);
    }
    return widget;
}

}
