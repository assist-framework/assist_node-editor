#include <assist/core/visual/drawing/PinGui.h>
#include <assist/core/visual/drawing/NodeTaskGui.h>
#include <assist/core/visual/drawing/DataNodeGui.h>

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

void PinIn::draw(NodeView * /*fw*/, bool callBack, int alpha) {
    ed::BeginPin(m_ID, ed::PinKind::Input);
    DrawPinIcon(m_info,callBack,alpha);
    ed::EndPin();
}

void PinOut::draw(NodeView * /*fw*/, bool callBack, int alpha ) {
    ed::BeginPin(m_ID, ed::PinKind::Output);
//    DrawPinIcon(m_info,callBack,alpha);
    ax::Widgets::IconType iconType = ax::Widgets::IconType::Diamond;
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
	ImColor color(153, 102, 51);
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

