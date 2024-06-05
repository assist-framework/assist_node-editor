#include <assist/visual/drawing/PinGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>

namespace assist::visual {

static void DrawPinIcon(const std::type_info & type_info, bool hasCallBack = false, int alpha = 255) {
	ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;
	//        ImColor  color = GetIconColor(pin.Type);
	//        color.Value.w = alpha / 255.0f;
	//        switch (pin.Type)
	//        {
	//            case PinType::Flow:     iconType = IconType::Flow;   break;
	//            case PinType::Bool:     iconType = IconType::Circle; break;
	//            case PinType::Int:      iconType = IconType::Circle; break;
	//            case PinType::Float:    iconType = IconType::Circle; break;
	//            case PinType::String:   iconType = IconType::Circle; break;
	//            case PinType::Object:   iconType = IconType::Circle; break;
	//            case PinType::Function: iconType = IconType::Circle; break;
	//            case PinType::Delegate: iconType = IconType::Square; break;
	//            default:
	//                return;
	//        }

	int type = type_info.hash_code();
	unsigned char R = (type & 0xff);
	unsigned char G = (type & 0xff00) >> 8;
	unsigned char B = (type & 0xff0000) >> 16;

	const int s_PinIconSize = 24;
	ImColor color(R*(alpha/255.0), G*(alpha/255.0), B*(alpha/255.0),alpha);
	ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, hasCallBack, color, ImColor(32, 32, 32, alpha));
}

void LinkGui::draw_link(NodeView * fw) {
    PinIn::SPtr pin_in = getPinIn();
    PinOut::SPtr pin_out = getPinOut();

    if (pin_in == NULL) return;
    if (pin_out == NULL) return;

    ImColor color_link(255,255,255);

    ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);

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
}



void DataSignalPinIn::draw(NodeView * /*fw*/, bool callBack, int alpha) {
    ed::BeginPin(m_ID, ed::PinKind::Input);

    ax::Widgets::IconType iconType = ax::Widgets::IconType::Flow;

    const int s_PinIconSize = 24;
    int type = m_info.hash_code();
    unsigned char R = (type & 0xff);
    unsigned char G = (type & 0xff00) >> 8;
    unsigned char B = (type & 0xff0000) >> 16;
    ImColor color(R*(alpha/255.0), G*(alpha/255.0), B*(alpha/255.0),alpha);
    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, callBack, color, ImColor(32, 32, 32, alpha));

    ed::EndPin();
}

void PinIn::draw(NodeView * /*fw*/, bool callBack, int alpha) {
    ed::BeginPin(m_ID, ed::PinKind::Input);
    DrawPinIcon(m_info,callBack,alpha);
    ed::EndPin();
}

void PinOut::draw(NodeView * /*fw*/, bool callBack, int alpha ) {
    ed::BeginPin(m_ID, ed::PinKind::Output);
//    DrawPinIcon(m_info,callBack,alpha);
    ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;
    int type = m_info.hash_code();
    unsigned char R = (type & 0xff);
    unsigned char G = (type & 0xff00) >> 8;
    unsigned char B = (type & 0xff0000) >> 16;

//    const int s_PinIconSize = 24;
//    ImColor color(R, G, B);

    const int s_PinIconSize = 24;
    ImColor color(R*(alpha/255.0), G*(alpha/255.0), B*(alpha/255.0),alpha);
    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, callBack, color, ImColor(32, 32, 32, alpha));

    ed::EndPin();
}

void PinSignalOut::draw(NodeView * /*fw*/, bool connected, int alpha ) {
    ed::BeginPin(m_ID, ed::PinKind::Output);

    ax::Widgets::IconType iconType = ax::Widgets::IconType::Flow;

    const int s_PinIconSize = 24;
    int type = m_info.hash_code();
    unsigned char R = (type & 0xff);
    unsigned char G = (type & 0xff00) >> 8;
    unsigned char B = (type & 0xff0000) >> 16;
    ImColor color(R*(alpha/255.0), G*(alpha/255.0), B*(alpha/255.0),alpha);
    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));

    ed::EndPin();
}

void PinDataIn::draw(NodeView * /*fw*/, bool callBack, int alpha ) {
    ed::BeginPin(m_ID, ed::PinKind::Input);
    ax::Widgets::IconType iconType = ax::Widgets::IconType::Diamond;

//    DrawPinIcon(m_info,callBack,alpha);

    int type = m_info.hash_code();
    unsigned char R = (type & 0xff);
    unsigned char G = (type & 0xff00) >> 8;
    unsigned char B = (type & 0xff0000) >> 16;

//    const int s_PinIconSize = 24;
//    ImColor color(R, G, B);

    const int s_PinIconSize = 24;
    ImColor color(R*(alpha/255.0), G*(alpha/255.0), B*(alpha/255.0),alpha);
    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, callBack, color, ImColor(32, 32, 32, alpha));

    ed::EndPin();
}

void PinDataOut::draw(NodeView * /*fw*/, bool callBack, int alpha ) {
    ed::BeginPin(m_ID, ed::PinKind::Output);
    ax::Widgets::IconType iconType = ax::Widgets::IconType::Diamond;

//    DrawPinIcon(m_info,callBack,alpha);

    int type = m_info.hash_code();
    unsigned char R = (type & 0xff);
    unsigned char G = (type & 0xff00) >> 8;
    unsigned char B = (type & 0xff0000) >> 16;

//    const int s_PinIconSize = 24;
//    ImColor color(R, G, B);

    const int s_PinIconSize = 24;
    ImColor color(R*(alpha/255.0), G*(alpha/255.0), B*(alpha/255.0),alpha);
    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, callBack, color, ImColor(32, 32, 32, alpha));

    ed::EndPin();
}

void PinSig::draw(NodeView * /*fw*/, bool connected,int alpha) {
    ed::BeginPin(m_ID, ed::PinKind::Input);

	ax::Widgets::IconType iconType = ax::Widgets::IconType::Flow;

	const int s_PinIconSize = 24;
    int type = m_info.hash_code();
    unsigned char R = (type & 0xff);
    unsigned char G = (type & 0xff00) >> 8;
    unsigned char B = (type & 0xff0000) >> 16;
    ImColor color(R*(alpha/255.0), G*(alpha/255.0), B*(alpha/255.0),alpha);
	ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));



    ed::EndPin();
}


void PinList::draw(NodeView * /*fw*/, bool connected,int alpha) {
    ed::BeginPin(m_ID, ed::PinKind::Input);

    ax::Widgets::IconType iconType = ax::Widgets::IconType::Grid;

    int type = m_info.hash_code();
    unsigned char R = (type & 0xff);
    unsigned char G = (type & 0xff00) >> 8;
    unsigned char B = (type & 0xff0000) >> 16;

    const int s_PinIconSize = 24;
    ImColor color(R, G, B);

    ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));



    ed::EndPin();
}

}

