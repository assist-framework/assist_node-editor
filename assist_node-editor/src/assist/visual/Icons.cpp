#include <assist/visual/Icons.h>

namespace assist::visual {

void drawDirectionTriangle(ImDrawList* drawList,const ImRect& rect,ImU32 color,assist::visual::SocketType type) {
    const float rect_w = rect.GetWidth();

    const float centerY =
        (rect.Min.y + rect.Max.y) * 0.5f;

    const float triangleSize = rect_w * 0.13f;

    if (type == assist::visual::OUTPUT)
    {
        const float x =
            rect.Max.x - rect_w * 0.10f;

        drawList->AddTriangleFilled(
            ImVec2(x, centerY),
            ImVec2(x - triangleSize, centerY - triangleSize),
            ImVec2(x - triangleSize, centerY + triangleSize),
            color);
    }
    else
    {
        const float x =
            rect.Min.x + rect_w * 0.10f;

        drawList->AddTriangleFilled(
            ImVec2(x, centerY),
            ImVec2(x + triangleSize, centerY - triangleSize),
            ImVec2(x + triangleSize, centerY + triangleSize),
            color);
    }
}

void PinIcon::drawCircleDiamand(
    ImDrawList* drawList,
    const ImRect& rect,
    bool filled,
    ImU32 color,
    SocketType type,
    ImU32 innerColor)
{
    const float rect_w = rect.GetWidth();

    const float triangleMargin =
        rect_w * 0.22f;

    const float centerOffset =
        (type == INPUT)
            ? triangleMargin * 0.35f
            : -triangleMargin * 0.35f;

    const ImVec2 center(
        (rect.Min.x + rect.Max.x) * 0.5f + centerOffset,
        (rect.Min.y + rect.Max.y) * 0.5f);

    const float outlineScale = rect_w * 0.65f / 24.0f;
    const int extraSegments = static_cast<int>(2 * outlineScale);


    // Diamond intérieur
    const float r = (0.6f * rect_w) / 2.0f;

    drawList->PathClear();
    drawList->PathLineTo(center + ImVec2( 0, -r));
    drawList->PathLineTo(center + ImVec2( r,  0));
    drawList->PathLineTo(center + ImVec2( 0,  r));
    drawList->PathLineTo(center + ImVec2(-r,  0));
    drawList->PathLineTo(center + ImVec2( 0, -r));

    if (filled)
    {
        drawList->PathFillConvex(color);
    }
    else
    {
        if (innerColor & 0xFF000000)
        {
            drawList->AddConvexPolyFilled(
                drawList->_Path.Data,
                drawList->_Path.Size,
                innerColor);
        }

        drawList->PathStroke(
            color,
            false,
            2.0f * outlineScale);
    }


    // Cercle extérieur
    const float circleRadius = (0.45f * rect_w) / 2.0f;

    if (innerColor & 0xFF000000)
    {
        drawList->AddCircleFilled(
            center,
            circleRadius,
            innerColor,
            12 + extraSegments);
    }

    drawList->AddCircle(
        center,
        circleRadius,
        color,
        12 + extraSegments,
        2.0f * outlineScale);

    drawDirectionTriangle(
        drawList,
        rect,
        color,
        type);
}

void PinIcon::drawCircle(
    ImDrawList* drawList,
    const ImRect& rect,
    bool filled,
    ImU32 color,
    SocketType type,
    ImU32 innerColor)
{
    const float rect_w = rect.GetWidth();

    const float outlineScale =
        rect_w / 24.0f;

    const int extraSegments =
        static_cast<int>(2 * outlineScale);

    const float triangleMargin =
        rect_w * 0.22f;

    const float centerOffset =
        (type == INPUT)
            ? triangleMargin * 0.35f
            : -triangleMargin * 0.35f;

    const ImVec2 center(
        (rect.Min.x + rect.Max.x) * 0.5f + centerOffset,
        (rect.Min.y + rect.Max.y) * 0.5f);

    if (!filled)
    {
        const float radius =
            0.5f * rect_w / 2.0f - 0.5f;

        if (innerColor & 0xFF000000)
        {
            drawList->AddCircleFilled(
                center,
                radius,
                innerColor,
                12 + extraSegments);
        }

        drawList->AddCircle(
            center,
            radius,
            color,
            12 + extraSegments,
            2.0f * outlineScale);
    }
    else
    {
        drawList->AddCircleFilled(
            center,
            0.5f * rect_w / 2.0f,
            color,
            12 + extraSegments);
    }

    drawDirectionTriangle(
        drawList,
        rect,
        color,
        type);
}

void PinIcon::drawDiamond(
    ImDrawList* drawList,
    const ImRect& rect,
    bool filled,
    ImU32 color,
    SocketType,
    ImU32 innerColor)
{
    const float rect_w =
        rect.GetWidth();

    const ImVec2 center(
        (rect.Min.x + rect.Max.x) * 0.5f,
        (rect.Min.y + rect.Max.y) * 0.5f);

    const float outlineScale =
        rect_w / 24.0f;

    const float r =
        filled
            ? 0.607f * rect_w / 2.0f
            : 0.607f * rect_w / 2.0f - 0.5f;

    drawList->PathClear();

    drawList->PathLineTo(center + ImVec2( 0, -r));
    drawList->PathLineTo(center + ImVec2( r,  0));
    drawList->PathLineTo(center + ImVec2( 0,  r));
    drawList->PathLineTo(center + ImVec2(-r,  0));

    drawList->PathLineTo(
        center + ImVec2(0.0f, -r + 0.5f));

    if (filled)
    {
        drawList->PathFillConvex(color);
    }
    else
    {
        if (innerColor & 0xFF000000)
        {
            drawList->AddConvexPolyFilled(
                drawList->_Path.Data,
                drawList->_Path.Size,
                innerColor);
        }

        drawList->PathStroke(
            color,
            false,
            2.0f * outlineScale);
    }
}

void PinIcon::drawFlow(
    ImDrawList* drawList,
    const ImRect& rect,
    bool filled,
    ImU32 color,
    SocketType type,
    ImU32 innerColor)
{
    const bool leftToRight =
        (type == OUTPUT);

    const float rect_w = rect.GetWidth();

    const float scale =
        rect_w / 24.0f;

    const float margin =
        2.0f * scale;

    const float rounding =
        0.1f * scale;

    const float tipRound =
        0.7f;

    const float thickness =
        2.0f * scale;

    ImRect canvas(
        rect.Min.x + margin,
        rect.Min.y + margin,
        rect.Max.x - margin,
        rect.Max.y - margin);

    const float canvas_w =
        canvas.GetWidth();

    const float canvas_h =
        canvas.GetHeight();

    const float left =
        canvas.Min.x + canvas_w * 0.15f;

    const float right =
        canvas.Max.x - canvas_w * 0.15f;

    const float top =
        canvas.Min.y + canvas_h * 0.10f;

    const float bottom =
        canvas.Max.y - canvas_h * 0.10f;

    const float centerY =
        (top + bottom) * 0.5f;

    ImVec2 tipTop;
    ImVec2 tip;
    ImVec2 tipBottom;

    float tailX;

    if (leftToRight)
    {
        tailX = left;

        tipTop =
            ImVec2(canvas.Min.x + canvas_w * 0.5f, top);

        tip =
            ImVec2(right, centerY);

        tipBottom =
            ImVec2(canvas.Min.x + canvas_w * 0.5f, bottom);
    }
    else
    {
        tailX = right;

        tipTop =
            ImVec2(canvas.Min.x + canvas_w * 0.5f, top);

        tip =
            ImVec2(left, centerY);

        tipBottom =
            ImVec2(canvas.Min.x + canvas_w * 0.5f, bottom);
    }

    drawList->PathLineTo(
        ImVec2(tailX, top) +
        ImVec2(0, rounding));

    drawList->PathBezierCubicCurveTo(
        ImVec2(tailX, top),
        ImVec2(tailX, top),
        ImVec2(
            tailX + (leftToRight ? rounding : -rounding),
            top));

    drawList->PathLineTo(tipTop);

    drawList->PathLineTo(
        tipTop + (tip - tipTop) * tipRound);

    drawList->PathBezierCubicCurveTo(
        tip,
        tip,
        tipBottom + (tip - tipBottom) * tipRound);

    drawList->PathLineTo(tipBottom);

    drawList->PathLineTo(
        ImVec2(
            tailX + (leftToRight ? rounding : -rounding),
            bottom));

    drawList->PathBezierCubicCurveTo(
        ImVec2(tailX, bottom),
        ImVec2(tailX, bottom),
        ImVec2(tailX, bottom) - ImVec2(0, rounding));

    if (!filled)
    {
        if (innerColor & 0xFF000000)
        {
            drawList->AddConvexPolyFilled(
                drawList->_Path.Data,
                drawList->_Path.Size,
                innerColor);
        }

        drawList->PathStroke(
            color,
            true,
            thickness);
    }
    else
    {
        drawList->PathFillConvex(color);
    }
}

void PinIcon::drawGrid(
    ImDrawList* drawList,
    const ImRect& rect,
    bool filled,
    ImU32 color,
    SocketType type,
    ImU32)
{
    const float rect_w =
        rect.GetWidth();

    const float outlineShift =
        (type == INPUT)
            ? -rect_w * 0.06f
            :  rect_w * 0.06f;

    const ImVec2 center(
        (rect.Min.x + rect.Max.x) * 0.5f + outlineShift,
        (rect.Min.y + rect.Max.y) * 0.5f);

    const float r =
        0.5f * rect_w / 2.0f;

    const float w =
        ceilf(r / 3.0f);

    const ImVec2 baseTl(
        floorf(center.x - w * 2.5f),
        floorf(center.y - w * 2.5f));

    const ImVec2 baseBr(
        floorf(baseTl.x + w),
        floorf(baseTl.y + w));

    ImVec2 tl = baseTl;
    ImVec2 br = baseBr;

    for (int i = 0; i < 3; ++i)
    {
        tl.x = baseTl.x;
        br.x = baseBr.x;

        drawList->AddRectFilled(tl, br, color);

        tl.x += w * 2;
        br.x += w * 2;

        if (i != 1 || filled)
            drawList->AddRectFilled(tl, br, color);

        tl.x += w * 2;
        br.x += w * 2;

        drawList->AddRectFilled(tl, br, color);

        tl.y += w * 2;
        br.y += w * 2;
    }

    drawDirectionTriangle(
        drawList,
        rect,
        color,
        type);
}

void PinIcon::drawMuxLink(ImDrawList* drawList,const ImRect& rect,ImU32 color,SocketType type,int pinCount) {
   bool leftToRight = (type == INPUT) ? false : true;

   pinCount = ImClamp(pinCount, 2, 3);

   const float w = rect.GetWidth();
   const float scale = w / 24.0f;
   const float thickness = 2.0f * scale;

   ImRect canvas(
       rect.Min.x + 3.0f * scale,
       rect.Min.y + 3.0f * scale,
       rect.Max.x - 3.0f * scale,
       rect.Max.y - 3.0f * scale);

   const float left  = canvas.Min.x;
   const float right = canvas.Max.x;
   const float centerY = canvas.GetCenter().y;

   // jonction proche du côté input
   const float junctionX =
       leftToRight
           ? canvas.Min.x + canvas.GetWidth() * 0.40f
           : canvas.Min.x + canvas.GetWidth() * 0.60f;

   float spacing = canvas.GetHeight() / (pinCount + 1);

   float y[3];
   for (int i = 0; i < pinCount; ++i)
       y[i] = canvas.Min.y + spacing * (i + 1);

   ImVec2 junction(junctionX, centerY);

   // === CÔTÉ INPUT ===
   float inputX  = leftToRight ? left : right;
   float outputX = leftToRight ? right : left;

   // branches vers jonction
   for (int i = 0; i < pinCount; ++i)
   {
       drawList->AddLine(
           ImVec2(inputX, y[i]),
           junction,
           color,
           thickness);
   }

   // ligne principale vers sortie
   float lineEndX = leftToRight
       ? outputX - 4.0f * scale
       : outputX + 4.0f * scale;

   drawList->AddLine(
       junction,
       ImVec2(lineEndX, centerY),
       color,
       thickness);

   // === mini roue côté sortie ===
   float r = 3.0f * scale;

   ImVec2 wheelCenter = leftToRight
       ? ImVec2(outputX - r - 1.0f * scale, centerY+1)
       : ImVec2(outputX + r + 1.0f * scale, centerY+0.5);

   drawList->AddCircleFilled(wheelCenter, r, color, 16);
}

void PinIcon::drawMuxSignal(ImDrawList* drawList,const ImRect& rect,ImU32 color,SocketType type,int pinCount) {
   bool leftToRight = (type == INPUT) ? false : true;

   pinCount = ImClamp(pinCount, 2, 3);

   const float w = rect.GetWidth();
   const float scale = w / 24.0f;
   const float thickness = 2.0f * scale;

   ImRect canvas(
       rect.Min.x + 3.0f * scale,
       rect.Min.y + 3.0f * scale,
       rect.Max.x - 3.0f * scale,
       rect.Max.y - 3.0f * scale);

   const float left  = canvas.Min.x;
   const float right = canvas.Max.x;
   const float centerY = canvas.GetCenter().y;

   const float junctionX =
       leftToRight
           ? canvas.Min.x + canvas.GetWidth() * 0.40f
           : canvas.Min.x + canvas.GetWidth() * 0.60f;

   float spacing = canvas.GetHeight() / (pinCount + 1);

   float y[3];
   for (int i = 0; i < pinCount; ++i)
       y[i] = canvas.Min.y + spacing * (i + 1);

   ImVec2 junction(junctionX, centerY);

   float inputX  = leftToRight ? left : right;
   float outputX = leftToRight ? right : left;

   // branches vers jonction
   for (int i = 0; i < pinCount; ++i)
   {
       drawList->AddLine(
           ImVec2(inputX, y[i]),
           junction,
           color,
           thickness);
   }

   // ligne principale
   float lineEndX = leftToRight
       ? outputX - 5.0f * scale
       : outputX + 5.0f * scale;

   drawList->AddLine(
       junction,
       ImVec2(lineEndX, centerY),
       color,
       thickness);

   // === flèche côté sortie ===
   float arrow = 6.0f * scale;

   if (leftToRight)
   {
       drawList->AddTriangleFilled(
           ImVec2(outputX, centerY),
           ImVec2(outputX - arrow, centerY - arrow * 0.6f + 0.5),
           ImVec2(outputX - arrow, centerY + arrow * 0.6f + 0.5),
           color);
   }
   else
   {
       drawList->AddTriangleFilled(
           ImVec2(outputX, centerY),
           ImVec2(outputX + arrow, centerY - arrow * 0.6f + 0.5),
           ImVec2(outputX + arrow, centerY + arrow * 0.6f + 0.5),
           color);
   }
}

void PinIcon::drawInterface(
    ImDrawList* drawList,
    const ImRect& rect,
    ImU32 color)
{
    const float s = rect.GetWidth() / 24.0f;
    const float t = 1.8f * s;

    const ImRect r(
        rect.Min.x + 3.0f * s,
        rect.Min.y + 3.0f * s,
        rect.Max.x - 3.0f * s,
        rect.Max.y - 3.0f * s);

    const ImVec2 c = r.GetCenter();

    // ------------------------------------------------------------
    // DATA
    // ------------------------------------------------------------

    const float d = 3.0f * s;

    drawList->AddQuad(
        ImVec2(c.x,     c.y - d),
        ImVec2(c.x + d, c.y),
        ImVec2(c.x,     c.y + d),
        ImVec2(c.x - d, c.y),
        color,
        t);

    // ------------------------------------------------------------
    // INTERFACE
    // ------------------------------------------------------------

    const float barH = 5.5f * s;

    // Les deux barres sont proches du losange
    const float bar1X = c.x - d - 2.0f * s;
    const float bar2X = bar1X - 2.5f * s;

    drawList->AddLine(
        ImVec2(bar1X, c.y - barH),
        ImVec2(bar1X, c.y + barH),
        color,
        t);

    drawList->AddLine(
        ImVec2(bar2X, c.y - barH),
        ImVec2(bar2X, c.y + barH),
        color,
        t);

    // ------------------------------------------------------------
    // ACCESS LINK
    // ------------------------------------------------------------

    const float linkStart = c.x + d;
    const float linkEnd   = r.Max.x;

    drawList->AddLine(
        ImVec2(linkStart, c.y),
        ImVec2(linkEnd, c.y),
        color,
        t);
}

void PinIcon::drawSofa(ImDrawList* drawList, const ImRect& rect, ImU32 color, ImU32 innerColor)
{
    const float width = rect.GetWidth();
    const float scale = width / 24.0f;
    const ImVec2 center = rect.GetCenter();
    const ImVec2 left(-0.5f, 0.5f), right(0.5f, 0.5f), top(0.f, -0.4f);
    drawList->PathClear();
    drawList->PathLineTo(center + 0.5f * width * left);
    drawList->PathLineTo(center + 0.5f * width * right);
    drawList->PathLineTo(center + 0.5f * width * top);
    drawList->PathLineTo(center + 0.5f * width * left);
    if (innerColor & 0xFF000000)
        drawList->AddConvexPolyFilled(drawList->_Path.Data, drawList->_Path.Size, innerColor);
    drawList->PathStroke(color, false, 2.0f * scale);
}

}
