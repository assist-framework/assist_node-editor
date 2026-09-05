#pragma once

#include <assist/visual/imgui.h>

namespace assist::visual {

enum SocketType {
    INPUT = 0,
    OUTPUT = 1
};

enum class SocketIconKind {
    CircleDiamond,
    Diamond,
    Interface,
    Circle,
    Flow,
    Grid,
    Sofa
};

class PinIcon {
public :

    static void drawCircleDiamand(ImDrawList* drawList,const ImRect& rect,bool filled,ImU32 color,SocketType,ImU32 innerColor);

    static void drawDiamond(ImDrawList* drawList,const ImRect& rect,bool filled,ImU32 color,SocketType type,ImU32 innerColor = IM_COL32(0,0,0,0));

    static void drawCircle(ImDrawList* drawList,const ImRect& rect,bool filled,ImU32 color,SocketType type,ImU32 innerColor = IM_COL32(0,0,0,0));

    static void drawFlow(ImDrawList* drawList,const ImRect& rect,bool filled,ImU32 color,SocketType type,ImU32 innerColor = IM_COL32(0,0,0,0));

    static void drawGrid(ImDrawList* drawList,const ImRect& rect,bool filled,ImU32 color,SocketType type,ImU32 innerColor = IM_COL32(0,0,0,0));

    static void drawMuxLink(ImDrawList* drawList,const ImRect& rect,ImU32 color,SocketType type,int pinCount = 3);

    static void drawMuxSignal(ImDrawList* drawList,const ImRect& rect,ImU32 color,SocketType type,int pinCount = 3);

    static void drawInterface(ImDrawList* drawList, const ImRect& rect, ImU32 color);

    static void drawSofa(ImDrawList* drawList, const ImRect& rect, ImU32 color, ImU32 innerColor);

};

}
