#include <assist/visual/drawing/PinGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>

namespace assist::visual {



inline void fill_signal_message(std::stringstream & msg, core::BaseSignalOut * sig) {
    msg << sig->getName() << std::endl;

    if (sig->getRequirements().size()) {
        msg << "\t-Test Requirement on :" << std::endl;
        for (auto req: sig->getRequirements()) {
            msg << "\t  *" << req->getClassName() << std::endl;
        }
    }

    if (sig->getInputs().size()) {
        msg << "\t-Notify Inputs on :" << std::endl;
        for (auto req: sig->getInputs()) {
            msg << "\t  *" << req->getClassName() << std::endl;
        }
    }

    if (sig->getExecMap().size()) {
        msg << "\t-Exec :" << std::endl;
        for (auto in: sig->getExecMap()) {
            for (auto t : in.second) {
                msg << "\t  *" << t->getName() << std::endl;
            }
        }
    }
    msg << std::endl;
}

bool NodePinGui::isConnected(NodeView * fw) {
    auto & links = fw->getLinks();
    for (unsigned i=0;i<links.size();i++) {
        if (links[i]->getPinIn().lock().get() == this) return true;
        if (links[i]->getPinOut().lock().get() == this) return true;
    }
    return false;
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
        Connectable * c = getOwner();
        std::stringstream msg;

        core::BaseConnectable::SPtr data = pin->getOwner()->getBaseConnectable(pin->type()).lock();

        msg << core::helper::NameDecoder::decodeFullClassName(c->getTypeInfo());
        if (auto d = std::dynamic_pointer_cast<core::BaseDataContainer>(data))
            msg << "(" << d->getNbModification() << ")" << std::endl;
        else msg << std::endl;

        msg << "****************************" << std::endl;

        if (! data->getHelp().empty()) {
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

        if (auto sig = std::dynamic_pointer_cast<core::SignalHandler>(data)) {
            for (auto it = sig->getOutputSignals().cbegin();it!=sig->getOutputSignals().cend();it++) {
                fill_signal_message(msg,(*it).get());
            }
        } else if (auto sig = std::dynamic_pointer_cast<core::BaseSignalOut>(data)) {
            fill_signal_message(msg,sig.get());
        }

        //        auto help = data->internalData().get_from_xml<core::InternalDataHelp>().lock();
        //        if (help) {
        //            msg << "-----------NOTE-----------" << std::endl;
        //            msg << help->d_help.getValue() << std::endl;
        //        }

        ImVec2 initCursor = ImGui::GetCursorPos();
        ImGui::SetCursorPos(ImGui::GetMousePos());
        ImVec2 currCursor = ImGui::GetCursorPos();

        ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
        float padding = ImGui::GetTextLineHeight() ;

        ImGui::GetWindowDrawList()->AddRectFilled(currCursor + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), currCursor + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                                  ImColor(80, 106, 133), padding*0.2);
        ImGui::GetWindowDrawList()->AddText(currCursor+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );

        ImGui::SetCursorPos(initCursor);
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

    auto p_in_id = pin_in->getInPinId();
    if (p_in_id == ed::PinId::Invalid) return;
    auto p_out_id = pin_out->getOutPinId();
    if (p_out_id == ed::PinId::Invalid) return;

    ed::Link(m_linkID,p_in_id,p_out_id,color_link, 2.0f);


#ifdef DISABLE8DURING_NOGROUP
    //this code was supposed to compute new control point if node was on the left or wirte of the pin
    //it uses getOwnerNode that has disapeared since sofaref do not have assist nodes

    auto in = fw->getNodeEditor()->FindPin(pin_in->getId());
    auto out = fw->getNodeEditor()->FindPin(pin_out->getId());

//    const auto line = in->GetClosestLine(out);

    ImVec2 m_Start = in->m_Bounds.Min;
    ImVec2 m_End   = out->m_Bounds.Min;

    if (m_Start.x - m_End.x < 0) {
        auto owner_src = pin_in->getOwnerNode();
        auto owner_dst = pin_out->getOwnerNode();

        float y_src;
        float y_dst;

        const std::string & cid = fw->getContextId();

        float x_src;//
        float x_dst;//

//        float x_dir = m_End.x - m_Start.x;
        if (m_Start.y < m_End.y) {
            if (m_Start.y + owner_src->getSize(cid)[1] < m_End.y ) {
//                std::cout << "2) " << std::endl;
                y_src = owner_src->getPosition(cid)[1] + owner_src->getSize(cid)[1] - m_Start.y;
                y_dst = owner_dst->getPosition(cid)[1] - m_End.y;

//                x_dir = std::max(fabs(y_src),fabs(y_dst))*3;
                x_src = -std::max(y_src,200.0f)*2;//fw->getNodeEditor()->GetStyle().LinkStrength);
                x_dst = std::max(y_dst,200.0f)*2;//fw->getNodeEditor()->GetStyle().LinkStrength);
            } else {
//                std::cout << "3) " << std::endl;
//                y_src = owner_src->getPosition(cid)[1] - m_Start.y;
//                y_dst = owner_src->getPosition(cid)[1] - m_End.y;
//                y_src = std::max(y_src,y_dst)*2;
//                x_dir = fw->getNodeEditor()->GetStyle().LinkStrength;
                y_src = -fw->getNodeEditor()->GetStyle().LinkStrength;
                y_dst = -fw->getNodeEditor()->GetStyle().LinkStrength;
                x_src = -fw->getNodeEditor()->GetStyle().LinkStrength*2;
                x_dst = fw->getNodeEditor()->GetStyle().LinkStrength*2;
            }
        } else {
            if (m_End.y + owner_dst->getSize(cid)[1] < m_Start.y ) {
//                std::cout << "1) " << std::endl;
                y_src = owner_src->getPosition(cid)[1] - m_Start.y;
                y_dst = owner_dst->getPosition(cid)[1] + owner_dst->getSize(cid)[1] - m_End.y;

//                x_dst = std::max(fabs(y_src),fabs(y_dst))*3;
                x_src = -std::max(y_src,200.0f)*2;//fw->getNodeEditor()->GetStyle().LinkStrength);
                x_dst = std::max(y_dst,200.0f)*2;//fw->getNodeEditor()->GetStyle().LinkStrength);
            } else {
//                std::cout << "4) " << std::endl;
//                y_src = owner_dst->getPosition(cid)[1] - m_Start.y;
//                y_dst = owner_dst->getPosition(cid)[1] - m_End.y;
                y_src = -fw->getNodeEditor()->GetStyle().LinkStrength;
                y_dst = -fw->getNodeEditor()->GetStyle().LinkStrength;

                x_src = -fw->getNodeEditor()->GetStyle().LinkStrength*2;
                x_dst = fw->getNodeEditor()->GetStyle().LinkStrength*2;
            }
        }


        memcpy(m_src_strenght,in,sizeof(ax::NodeEditor::Detail::Pin));
        memcpy(m_dst_strenght,out,sizeof(ax::NodeEditor::Detail::Pin));
        ((ax::NodeEditor::Detail::Pin*) m_src_strenght)->m_Strength = 1;//
        ((ax::NodeEditor::Detail::Pin*) m_dst_strenght)->m_Strength = 1;//


//        ImVec2 dir = m_Start-m_End;
//        dir.x = std::min(-500.0f,dir[0]);
//        dir.x = std::min(-s,dir[0]);
//        dir.y *= 0.5;

        ((ax::NodeEditor::Detail::Pin*) m_src_strenght)->m_Dir = ImVec2(x_src,y_src);
        ((ax::NodeEditor::Detail::Pin*) m_dst_strenght)->m_Dir = ImVec2(x_dst,y_dst);

        ax::NodeEditor::Detail::Link * link = fw->getNodeEditor()->FindLink(m_linkID);
        link->m_StartPin = (ax::NodeEditor::Detail::Pin*) &m_src_strenght;
        link->m_EndPin = (ax::NodeEditor::Detail::Pin*) &m_dst_strenght;
    }
#endif
    if (fw->get_show_flow()) {
        auto base_c_in = pin_in->getBaseConnectable(INPUT).lock();
        if (base_c_in == NULL) return;
        auto base_c_out = pin_out->getBaseConnectable(OUTPUT).lock();
        if (base_c_out == NULL) return;

        unsigned nb_in = base_c_in->getNbEvent(base_c_out.get());
        unsigned nb_out = base_c_out->getNbEvent(base_c_in.get());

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

