#pragma once

#include <imgui.h>

// Dear ImGui 1.92.8 swapped the trailing `flags` and `thickness` arguments of
// AddRect(), AddPolyline() and PathStroke().  Keep Assist and the bundled
// custom drawing source buildable against both sides of that API change.
namespace assist::visual::imgui_compat {

inline void addRect(ImDrawList* drawList,
                    const ImVec2& min,
                    const ImVec2& max,
                    ImU32 color,
                    float rounding = 0.0f,
                    ImDrawFlags flags = ImDrawFlags_None,
                    float thickness = 1.0f)
{
#if defined(IMGUI_VERSION_NUM) && IMGUI_VERSION_NUM >= 19280
    drawList->AddRect(min, max, color, rounding, thickness, flags);
#else
    drawList->AddRect(min, max, color, rounding, flags, thickness);
#endif
}

inline void addPolyline(ImDrawList* drawList,
                        const ImVec2* points,
                        int pointCount,
                        ImU32 color,
                        ImDrawFlags flags,
                        float thickness)
{
#if defined(IMGUI_VERSION_NUM) && IMGUI_VERSION_NUM >= 19280
    drawList->AddPolyline(points, pointCount, color, thickness, flags);
#else
    drawList->AddPolyline(points, pointCount, color, flags, thickness);
#endif
}

inline void pathStroke(ImDrawList* drawList,
                       ImU32 color,
                       ImDrawFlags flags = ImDrawFlags_None,
                       float thickness = 1.0f)
{
#if defined(IMGUI_VERSION_NUM) && IMGUI_VERSION_NUM >= 19280
    drawList->PathStroke(color, thickness, flags);
#else
    drawList->PathStroke(color, flags, thickness);
#endif
}

inline bool beginChild(const char* id,
                       const ImVec2& size,
                       bool border = false,
                       ImGuiWindowFlags flags = 0)
{
#if defined(IMGUI_VERSION_NUM) && IMGUI_VERSION_NUM >= 19000
    const ImGuiChildFlags childFlags = border ? ImGuiChildFlags_Borders : ImGuiChildFlags_None;
    return ImGui::BeginChild(id, size, childFlags, flags);
#else
    return ImGui::BeginChild(id, size, border, flags);
#endif
}

} // namespace assist::visual::imgui_compat
