#include <assist/visual/drawing/PinGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>

namespace assist::visual {



inline void fill_signal_message(std::stringstream & msg, core::BaseSignal * sig) {
    msg << core::helper::NameDecoder::decodeClassName(sig->getType()) << std::endl;

    if (sig->getRequirements().size()) {
        msg << "\t-Test Requirement on :" << std::endl;
        for (auto req: sig->getRequirements()) {
            msg << "\t  *" << req->getClassName() << std::endl;
        }
    }

    if (sig->getTaskInputs().size()) {
        msg << "\t-Notify Inputs on :" << std::endl;
        for (auto req: sig->getTaskInputs()) {
            msg << "\t  *" << req->getClassName() << std::endl;
        }
    }

    if (sig->getExecMap().size()) {
        msg << "\t-Exec :" << std::endl;
        for (auto & in: sig->getExecMap()) {
            msg << "\t  *" << in->getName() << std::endl;
        }
    }
    msg << std::endl;
}

void GuiPinData::showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) {
    GuiPinData * pin = this;

    if(pin != hoover) {
        beginHooverTime = std::chrono::system_clock::now();
        hoover = pin;
        return;
    }

    if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - beginHooverTime).count() > HOVER_TIME)
    {
        ConnectablePin * c = getOwner();
        std::stringstream msg;

        core::BaseConnectable::SPtr data = pin->getOwner()->getBaseConnectable(pin->type()).lock();
        if (! data) return;

        msg << core::helper::NameDecoder::decodeFullClassName(c->getTypeInfo());
        if (auto d = std::dynamic_pointer_cast<core::BaseDataSignal>(data))
            msg << "(" << d->getNbModification() << ")" << std::endl;
        else msg << std::endl;

        msg << "****************************" << std::endl;

        if (! std::string(data->getHelp()).empty()) {
            msg << data->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }

        //            msg << d->getValueString();
        //            msg << "****************************" << std::endl;
        //        } else if (auto l = std::dynamic_pointer_cast<core::BaseDataLink>(data)) {
        //            if (l->isConnected()) {
        //                msg << l->getLinked()->getValueString();
        //                msg << "****************************" << std::endl;
        //            }
        //        }

        if (auto sig = std::dynamic_pointer_cast<core::BaseConnectable>(data)) {
            fill_signal_message(msg,&sig->signal_connection);
            fill_signal_message(msg,&sig->signal_disconnection);
        }

        if (auto sig = std::dynamic_pointer_cast<core::BaseDataSignal>(data)) {
            for (auto it = sig->getSignals().cbegin();it!=sig->getSignals().cend();it++) {
                fill_signal_message(msg,*it);
            }
            // fill_signal_message(msg,&sig->signal_validation);
            // fill_signal_message(msg,&sig->signal_invalidation);
        }

        if (auto sig = std::dynamic_pointer_cast<core::BaseSignalOut>(data)) {
            fill_signal_message(msg,sig->getSignal());
        }

        //        auto help = data->internalData().get_from_xml<core::InternalDataHelp>().lock();
        //        if (help) {
        //            msg << "-----------NOTE-----------" << std::endl;
        //            msg << help->d_help.getValue() << std::endl;
        //        }

        msg << "-----------IN/OUT-----------" << std::endl;
        auto & input = data->getInputs();
        if (input.size()) {
            msg << "Inputs:" << std::endl;
            for (auto it=input.cbegin();it!=input.cend();it++) {
                msg << "   *" << (*it)->getName() << std::endl;
            }
        }


        auto & output = data->getOutputs();
        if (output.size()) {
            msg << "Outputs:" << std::endl;
            for (auto it=output.cbegin();it!=output.cend();it++) {
                msg << "   *" << (*it)->getName() << std::endl;
            }
        }

        ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
        float padding = ImGui::GetTextLineHeight() ;

        ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetMousePos() + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding),
                                                  ImGui::GetMousePos() + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                                  ImColor(80, 106, 133), padding*0.2);
        ImGui::GetWindowDrawList()->AddText(ImGui::GetMousePos()+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );
    }
}

// void Connectable::update_event(LinkGui * link) {
// //        auto s = getOwner();
// //        if (s == NULL) return;

//     if (link->getPinIn()->getOwner() == this) {
//         core::BaseConnectable * in = getBaseConnectable(INPUT).lock().get();
//         core::BaseConnectable * out = link->getPinOut()->getOwner()->getBaseConnectable(OUTPUT).lock().get();


//         link->update_in_event(in->getNbEvent(out));
//         link->update_out_event(out->getNbEvent(in));

// //        std::vector<core::BaseConnectable *> _in;
// //        std::vector<core::BaseConnectable *> _out;
// //        in->getInputs(_in);
// //        out->getOutputs(_out);

// //        for (unsigned i=0;i<_in.size();i++) {
// //            if (_in[i] == out) {
// //                link->update_in_event(in->getNbEvent(out));
// //            }
// //        }

// //        for (unsigned i=0;i<_out.size();i++) {
// //            if (_out[i] == in) {
// //                link->update_in_event(out->getNbEvent(in));
// //            }
// //        }

//     }

//     if (link->getPinOut()->getOwner() == this) {
//         core::BaseConnectable * in = link->getPinIn()->getOwner()->getBaseConnectable(INPUT).lock().get();
//         core::BaseConnectable * out = getBaseConnectable(OUTPUT).lock().get();

//         link->update_in_event(in->getNbEvent(out));
//         link->update_out_event(out->getNbEvent(in));

// //        std::vector<core::BaseConnectable *> _in;
// //        std::vector<core::BaseConnectable *> _out;

// //        in->getInputs(_in);
// //        out->getOutputs(_out);

// //        for (unsigned i=0;i<_in.size();i++) {
// //            if (_in[i] == out) {
// //                link->update_out_event(out->getNbEvent(in));
// //            }
// //        }

// //        for (unsigned i=0;i<_out.size();i++) {
// //            if (_out[i] == in) {
// //                link->update_in_event(in->getNbEvent(out));
// //            }
// //        }
//     }
// }

inline ImColor type_to_color(const std::type_info & type_info,int alpha) {
    int type = type_info.hash_code();
    unsigned char R = (type & 0xff);
    unsigned char G = (type & 0xff00) >> 8;
    unsigned char B = (type & 0xff0000) >> 16;

    return ImColor(R*(alpha/255.0), G*(alpha/255.0), B*(alpha/255.0),alpha);
}

void LinkGui::disconnect() {
    // ed::DeleteLink(m_linkID);

    auto pin_in = m_pinIn.lock();
    if (pin_in == NULL) return;
    auto pin_out = m_pinOut.lock();
    if (pin_out == NULL) return;

    auto base_c_in = pin_in->getBaseConnectable(INPUT).lock();
    if (base_c_in == NULL) return;

    auto base_c_out = pin_out->getBaseConnectable(OUTPUT).lock();
    if (base_c_out == NULL) return;

    base_c_in->delInput(base_c_out.get());
    // base_c_in->delOutput(base_c_out.get());
    // base_c_out->delInput(base_c_in.get());
    base_c_out->delOutput(base_c_in.get());

    // m_pinIn = std::weak_ptr<NodePinGui>();
    // m_pinOut = std::weak_ptr<NodePinGui>();
}

void LinkGui::draw_link(NodeView * fw) {
    ImColor color_link(255,255,255);

    auto pin_in = m_pinIn.lock();
    if (pin_in == NULL) return;
    auto pin_out = m_pinOut.lock();
    if (pin_out == NULL) return;

    auto p_in_id = pin_in->getPinDataIn();
    if (p_in_id == NULL) return;
    auto p_out_id = pin_out->getPinDataOut();
    if (p_out_id == NULL) return;

    ed::Link(m_linkID,p_in_id->getId(),p_out_id->getId(),color_link, 2.0f);

    ax::NodeEditor::Detail::Link * link = fw->getNodeEditor()->FindLink(m_linkID);

    auto in = fw->getNodeEditor()->FindPin(p_in_id->getId());
    auto out = fw->getNodeEditor()->FindPin(p_out_id->getId());

    if (in == NULL) return;
    if (out == NULL) return;

    ImVec2 m_Start = in->m_Bounds.Min;
    ImVec2 m_End   = out->m_Bounds.Min;

    if (m_Start.x < m_End.x) {
        float max_dist = 500;
        float max_force = 5;
        float v = std::min(m_End.x - m_Start.x,max_dist)/max_dist;
        link->m_StartPin->m_Dir = link->m_StartPin->m_Dir * (1.0-v) + ImVec2(-max_force,0) * v;
        link->m_EndPin->m_Dir = link->m_EndPin->m_Dir * (1.0-v) + ImVec2(max_force,0)*v;
    }

    if (fw->get_show_flow()) {
        auto base_c_in = pin_in->getBaseConnectable(INPUT).lock();
        if (base_c_in == NULL) return;
        auto base_c_out = pin_out->getBaseConnectable(OUTPUT).lock();
        if (base_c_out == NULL) return;

        unsigned nb_in = base_c_in->getNbEvent();
        unsigned nb_out = base_c_out->getNbEvent();

        if (m_in_flow != nb_in) {
            m_in_flow = nb_in;
            ed::Flow(m_linkID,ax::NodeEditor::FlowDirection::Forward);
        }

        if (m_out_flow != nb_out) {
            m_out_flow = nb_out;
            ed::Flow(m_linkID,ax::NodeEditor::FlowDirection::Backward);
        }
    }
}

void DataSignalPinIn::draw(NodeView * /*fw*/, bool callBack, int alpha) {
    ed::BeginPin(m_ID, ed::PinKind::Input);

    ax::Widgets::IconType iconType = ax::Widgets::IconType::Flow;

    const int s_PinIconSize = 24;
    ImColor color = type_to_color(m_info,alpha);
    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, callBack, color, ImColor(32, 32, 32, alpha));

    ed::EndPin();
}

void PinIn::draw(NodeView * /*fw*/, bool callBack, int alpha) {
    ed::BeginPin(m_ID, ed::PinKind::Input);
    ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

    const int s_PinIconSize = 24;
    ImColor color = type_to_color(m_info,alpha);
    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, callBack, color, ImColor(32, 32, 32, alpha));

    ed::EndPin();
}

void PinOut::draw(NodeView * /*fw*/, bool callBack, int alpha) {
    ed::BeginPin(m_ID, ed::PinKind::Output);

    ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

    const int s_PinIconSize = 24;
    ImColor color = type_to_color(m_info,alpha);
    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, callBack, color, ImColor(32, 32, 32, alpha));

    ed::EndPin();
}

void PinSignalOut::draw(NodeView * /*fw*/, bool connected, int alpha) {
    ed::BeginPin(m_ID, ed::PinKind::Output);

    ax::Widgets::IconType iconType = ax::Widgets::IconType::Flow;

    const int s_PinIconSize = 24;
    ImColor color = type_to_color(m_info,alpha);
    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));

    ed::EndPin();
}

void PinDataIn::draw(NodeView * /*fw*/, bool callBack, int alpha) {
    ed::BeginPin(m_ID, ed::PinKind::Input);
    ax::Widgets::IconType iconType = ax::Widgets::IconType::Diamond;
//    ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

    const int s_PinIconSize = 24;
    ImColor color = type_to_color(m_info,alpha);
    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, callBack, color, ImColor(32, 32, 32, alpha));

    ed::EndPin();
}

void PinDataOut::draw(NodeView * /*fw*/, bool callBack, int alpha ) {
    ed::BeginPin(m_ID, ed::PinKind::Output);
    ax::Widgets::IconType iconType = ax::Widgets::IconType::Diamond;

    const int s_PinIconSize = 24;
    ImColor color = type_to_color(m_info,alpha);
    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, callBack, color, ImColor(32, 32, 32, alpha));

    ed::EndPin();
}

void PinSig::draw(NodeView * /*fw*/, bool connected,int alpha) {
    ed::BeginPin(m_ID, ed::PinKind::Input);

	ax::Widgets::IconType iconType = ax::Widgets::IconType::Flow;

	const int s_PinIconSize = 24;
    ImColor color = type_to_color(m_info,alpha);
	ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));

    ed::EndPin();
}

void PinList::draw(NodeView * /*fw*/, bool connected,int alpha) {
    ed::BeginPin(m_ID, ed::PinKind::Input);

    ax::Widgets::IconType iconType = ax::Widgets::IconType::Grid;

    const int s_PinIconSize = 24;
    ImColor color = type_to_color(m_info,alpha);

    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));

    ed::EndPin();
}

}

