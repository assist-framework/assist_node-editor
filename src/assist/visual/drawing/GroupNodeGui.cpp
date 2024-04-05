#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/NodeView.h>

namespace assist::visual {

WidgetData::SPtr GroupNodeGui::getWidget() {
    return NULL;
}

Vec4f GroupNodeGui::getColor(NodeView * fw) {
    if (m_setColor) return m_color;
    else return fw->p_task_color.getValue();
}

void GroupNodeGui::drawHeader(NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;

////    auto size = ed::GetNodeSize(getId());

    ContextParam & node_param = m_params[fw->getContextId()];
    std::string taskType = //std::string("TaskNode<") +
                           node->getClassName()
                           //+ std::string(">")
                           ;

    double name_size = ImGui::CalcTextSize(node->getName().c_str()).x;
    double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;


    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0] + node_param.size[0] * 0.5 - name_size * 0.5,
                               node_param.cursor_position[1]));

    ImGui::TextUnformatted(node->getName().c_str());

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0] + node_param.size[0] * 0.5 - class_template_size * 0.5,
                               node_param.cursor_position[1] + 15));
    ImGui::TextUnformatted(taskType.c_str());

    ImGui::Spacing();
    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    node_param.header_size = Vec2d(std::max(name_size,class_template_size),
                                   ImGui::GetCursorPos().y - node_param.cursor_position[1]);
}

void GroupNodeGui::drawPins(NodeView * fw) {
//    auto node = m_node.lock();
//    if (!node) return;

////    ImGui::Spacing();
//    ContextParam & node_param = m_params[fw->getContextId()];
//    ImVec2 size(node_param.size[0],node_param.size[1]);

//    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
//                               node_param.cursor_position[1] + node_param.header_size[1]));

//    float sz_in = 0;
//    float sz_out = 0;
//    float sz_inout = 0;

//    double pos_y = ImGui::GetCursorPosY();
//    if (fw->show_signals()) {
//        bool has_signal = false;

//        for (auto it = node->getInputSignals().cbegin(); it != node->getInputSignals().cend(); it++) {
//            core::SignalIn::SPtr link = *it;
//            if (! link->isExported()) continue;
//            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link,this);
//            float calc = data_link->draw(fw, size.x);
//            sz_in = std::max(sz_in, calc);
//            has_signal = true;
//        }

//        double pos_y_signal = ImGui::GetCursorPosY();
//        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y));

//        for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
//            core::BaseSignalOut::SPtr link = *it;
//            if (! link->isExported()) continue;
//            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link,this);
//            float calc = data_link->draw(fw,size.x);
//            sz_out = std::max(sz_out,calc);
//            has_signal = true;
//        }

//        double y_signal_out = ImGui::GetCursorPosY();
//        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],std::max(pos_y_signal,y_signal_out)));
//        if (has_signal) {
//            ImGui::GetWindowDrawList()->AddRectFilled(
//                    ImGui::GetCursorScreenPos(),
//                    ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
//                    ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

//            ImGui::Spacing();
//        }
//    }

//    if (fw->show_data_links()) {
//        for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
//            core::BaseDataLinkInOut::SPtr link = *it;
//            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link,this);
//            float calc = data_link->draw(fw,size.x);
//            sz_inout = std::max(sz_inout,calc);
//        }

//        double pos_y_inout = ImGui::GetCursorPosY();

//        for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
//            core::BaseParameter::SPtr link = *it;

//            if (link->hasFlag(core::BaseParameter::EXPORT_IN)) {
//                ParamInPin::SPtr data_link = link->internalData().get_or_create<ParamInPin, ParamInPin>(link,this);
//                float calc = data_link->draw(fw, size.x);
//                sz_in = std::max(sz_in, calc);
//            }
//        }
//        for (auto it = node->getDataListInput().cbegin(); it != node->getDataListInput().cend(); it++) {
//            core::BaseDataListInput::SPtr link = *it;
//            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, DataListInputPin>(link,this);
//            float calc = data_link->draw(fw, size.x);
//            sz_in = std::max(sz_in, calc);
//        }
//        for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
//            core::BaseDataLinkIn::SPtr link = *it;
//            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link,this);
//            float calc = data_link->draw(fw,size.x);
//            sz_in = std::max(sz_in,calc);
//        }

//        double height_in = ImGui::GetCursorPosY();
//        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y_inout));

//        for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
//            core::BaseParameter::SPtr link = *it;

//            if (link->hasFlag(core::BaseParameter::EXPORT_OUT)) {
//                ParamOutPin::SPtr data_link = link->internalData().get_or_create<ParamOutPin, ParamOutPin>(link,this);
//                float calc = data_link->draw(fw, size.x);
//                sz_out = std::max(sz_out, calc);
//            }
//        }

//        for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
//            core::BaseDataLinkOut::SPtr link = *it;
//            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link,this);
//            float calc = data_link->draw(fw,size.x);
//            sz_out = std::max(sz_out,calc);
//        }

//        double height_out = ImGui::GetCursorPosY();
//        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],std::max(height_in,height_out)));
//    }

//    if (fw->show_tasks()) {
//        ImGui::GetWindowDrawList()->AddRectFilled(
//                ImGui::GetCursorScreenPos(),
//                ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
//        ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

//        m_task_hovered = NULL;
//        for(unsigned t=0;t<node->getTasks().size();t++) {
//            core::LocalTask* task = node->getTasks()[t].get();
//            double name_size = ImGui::CalcTextSize(task->getName().c_str()).x;

//            bool selected = false;
//            ImGui::SetCursorPosX(node_param.cursor_position[0]);
//            ImGui::Selectable("",&selected, 0, ImVec2(name_size,0));
//            ImGui::SameLine();
//            if (ImGui::IsItemHovered()) m_task_hovered = task;
//            ImGui::SetCursorPosX(node_param.cursor_position[0]);
//            if (task->isValid())
//                ImGui::TextColored(ImVec4(0,250,0,255), "%s", task->getName().c_str());
//            else
//                ImGui::TextColored(ImVec4(250,0,0,255), "%s", task->getName().c_str());
//        }
//    }

//    double sizeX = std::max(sz_in + sz_out + 100, sz_inout + 70);
//    node_param.pin_size = Vec2d(sizeX,ImGui::GetCursorPosY() - pos_y);
}

void GroupNodeGui::draw_links(const std::string & , NodeView * fw) {
//    auto node = m_node.lock();
//    if (!node) return;

//    if (fw->show_data_links()) {
//        for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
//            core::BaseDataLinkInOut::SPtr link = *it;
//            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link,this);
//            data_link->draw_links(fw);
//        }

//        for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
//            core::BaseDataLinkIn::SPtr link = *it;
//            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link,this);
//            data_link->draw_links(fw);
//        }

//        for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
//           core::BaseDataLinkOut::SPtr link = *it;
//            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link,this);
//            data_link->draw_links(fw);
//        }

//        for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
//            core::BaseDataListInput::SPtr link = *it;
//            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link,this);
//            data_link->draw_links(fw);
//        }
//    }

//    if (fw->show_signals()) {
//        for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
//            SignalIn::SPtr link = *it;
//            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link,this);
//            data_link->draw_links(fw);
//        }

//        for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
//            core::BaseSignalOut::SPtr link = *it;
//            if (! link->isExported()) continue;
//            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link,this);
//            data_link->draw_links(fw);
//        }
//    }
}

}
