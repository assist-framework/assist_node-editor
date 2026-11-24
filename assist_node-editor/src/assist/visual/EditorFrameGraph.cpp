#include <assist/visual/EditorFrameGraph.h>

// Pre-include every dependency used by the historical implementation before
// temporarily renaming its obsolete renderWidget() definition. This keeps the
// compatibility macro local to that one out-of-line member definition instead
// of leaking into declarations from other headers.
#include <assist/core/model/Context.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/ProxyLink.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/core/model/links/Signals.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/NodeGeometry.h>
#include <assist/visual/ImGuiCompat.h>
#include <assist/visual/UpdateLayout.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/drawing/ExportedPins.h>
#include <assist/visual/drawing/Links.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/core/model/links/Interface.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <cmath>
#include <algorithm>
#include <unordered_map>
#include <cassert>
#include <cctype>
#include <vector>

namespace ImGui {

// The legacy renderer still calls FrameNode::drawInlineWidget() while the new
// screen-space overlay owns the actual widget rendering. Keep the old call path
// alive for layout compatibility, but give it an empty clip rectangle. The
// BoundedWidget wrapper detects this empty region and returns before submitting
// any ImGui item, so the legacy pass is neither visible nor able to alter node
// content bounds.
inline void PushLegacyInlineWidgetClipRect(const ImVec2&, const ImVec2&, bool)
{
    ImGui::PushClipRect(ImVec2(-1000000.0f, -1000000.0f),
                        ImVec2(-1000000.0f, -1000000.0f), true);
}

} // namespace ImGui

// The historical implementation is still included as one translation unit, but
// only the obsolete inline-widget path is aliased. Node/group rendering now
// calls the canvas backend directly; expanded ChildCanvas visual-vs-hit geometry
// is owned explicitly by FrameNode.
#define renderWidget renderWidgetLegacyNoop
#define PushClipRect PushLegacyInlineWidgetClipRect
#include "EditorFrameGraphImplementation.h"
#undef PushClipRect
#undef renderWidget

namespace assist::visual {

ImVec2 FrameNode::visualNodeSize() const {
    if (m_hasVisualNodeSize)
        return m_visualNodeSize;

    if (!gui)
        return ImVec2(0.0f, 0.0f);

    const ed::NodeId id = frameId ? frameId : gui->getId();
    return id ? ed::GetNodeSize(id) : ImVec2(0.0f, 0.0f);
}

void FrameNode::setVisualNodeSize(const ImVec2& size) const {
    m_visualNodeSize = ImVec2(std::max(1.0f, size.x), std::max(1.0f, size.y));
    m_hasVisualNodeSize = true;
}

void FrameNode::clearVisualNodeSize() const {
    m_visualNodeSize = ImVec2(0.0f, 0.0f);
    m_hasVisualNodeSize = false;
}

void FrameNode::renderWidget(int /*tabsY*/, BaseNodeViewer* view) const {
    // `p_visible == false` remains semantically hidden: do not resubmit pins,
    // links, widgets, child canvases or interactions.  Keep only a passive,
    // very faint screen-space silhouette so the user can still understand where
    // a hidden node lives in the graph.  This deliberately reuses the post-node
    // overlay stage because the normal renderer has already skipped the node.
    if (gui && !gui->p_visible.getValue()) {
        Vec2d ghostPosition = gui->p_position.getValue();

        // Top-level roots store absolute canvas positions. Attached ChildCanvas
        // children store positions relative to their parent content area, so
        // recover their absolute slot from the parent that was rendered earlier
        // in this frame. Other hierarchical layouts can reuse their last known
        // absolute position when available.
        if (parent && graph && parent != graph->contextNode() && parent->gui) {
            if (parent->contextCanvas && !detached) {
                const Vec2d parentAbsolute = parent->gui->get_absolute_position();
                ghostPosition += parentAbsolute + Vec2d(0.0, parent->gui->m_header_size[1]);
            } else {
                const Vec2d cachedAbsolute = gui->get_absolute_position();
                if (std::isfinite(cachedAbsolute[0]) && std::isfinite(cachedAbsolute[1])
                    && (cachedAbsolute[0] != 0.0 || cachedAbsolute[1] != 0.0))
                    ghostPosition = cachedAbsolute;
            }
        }

        ImVec2 nodeSize = visualNodeSize();
        const Vec2d persistedSize = gui->p_size.getValue();
        nodeSize.x = std::max({nodeSize.x, static_cast<float>(persistedSize[0]), 140.0f});
        nodeSize.y = std::max({nodeSize.y, static_cast<float>(persistedSize[1]),
                               static_cast<float>(gui->m_header_size[1]), 60.0f});

        const ImVec2 canvasMin(static_cast<float>(ghostPosition[0]),
                               static_cast<float>(ghostPosition[1]));
        const ImVec2 canvasMax = canvasMin + nodeSize;
        const ImVec2 screenMin = ed::CanvasToScreen(canvasMin);
        const ImVec2 screenMax = ed::CanvasToScreen(canvasMax);
        const ImVec2 screenSize(std::max(1.0f, screenMax.x - screenMin.x),
                                std::max(1.0f, screenMax.y - screenMin.y));

        // Use the same active-canvas clip as widget overlays. Ghosts therefore
        // disappear cleanly under the side menu, editor toolbar and application
        // menu bar instead of becoming a new overlay that leaks outside canvas.
        const ImDrawList* canvasDrawList = ImGui::GetWindowDrawList();
        const ImVec2 canvasClipMin = canvasDrawList->GetClipRectMin();
        const ImVec2 canvasClipMax = canvasDrawList->GetClipRectMax();
        const ImVec2 visibleMin(std::max(screenMin.x, canvasClipMin.x),
                                std::max(screenMin.y, canvasClipMin.y));
        const ImVec2 visibleMax(std::min(screenMax.x, canvasClipMax.x),
                                std::min(screenMax.y, canvasClipMax.y));

        if (visibleMax.x > visibleMin.x && visibleMax.y > visibleMin.y) {
            const ImVec2 visibleSize(visibleMax.x - visibleMin.x,
                                     visibleMax.y - visibleMin.y);
            const float canvasWidth = std::max(1.0f, nodeSize.x);
            const float contentScale = std::clamp(screenSize.x / canvasWidth,
                                                  0.05f, 8.0f);
            const float rounding = ed::GetStyle().NodeRounding * contentScale;
            const std::string overlayName =
                "##assist_node_ghost_" +
                std::to_string(static_cast<unsigned long long>(
                    reinterpret_cast<std::uintptr_t>(gui)));

            ed::Suspend();

            ImGui::SetNextWindowPos(visibleMin, ImGuiCond_Always);
            ImGui::SetNextWindowSize(visibleSize, ImGuiCond_Always);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);

            const ImGuiWindowFlags flags =
                ImGuiWindowFlags_NoTitleBar |
                ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse |
                ImGuiWindowFlags_NoCollapse |
                ImGuiWindowFlags_NoSavedSettings |
                ImGuiWindowFlags_NoNav |
                ImGuiWindowFlags_NoInputs |
                ImGuiWindowFlags_NoBackground;

            const bool visible = ImGui::Begin(overlayName.c_str(), nullptr, flags);
            if (visible) {
                ImDrawList* drawList = ImGui::GetWindowDrawList();
                drawList->AddRectFilled(screenMin, screenMax,
                                        ImGui::GetColorU32(ImVec4(0.48f, 0.48f, 0.48f, 0.10f)),
                                        rounding);
                drawList->AddRect(screenMin, screenMax,
                                  ImGui::GetColorU32(ImVec4(0.72f, 0.72f, 0.72f, 0.18f)),
                                  rounding, ImDrawFlags_RoundCornersAll,
                                  std::max(1.0f, contentScale));

                ImGui::SetWindowFontScale(contentScale);
                const ImVec2 textOrigin = screenMin + ImVec2(12.0f * contentScale,
                                                              8.0f * contentScale);
                ImGui::SetCursorScreenPos(textOrigin);
                ImGui::PushStyleColor(ImGuiCol_Text,
                                      ImVec4(0.82f, 0.82f, 0.82f, 0.30f));
                ImGui::TextUnformatted(title.c_str());
                if (!subtitle.empty()) {
                    ImGui::PushStyleColor(ImGuiCol_Text,
                                          ImVec4(0.72f, 0.72f, 0.72f, 0.20f));
                    ImGui::TextUnformatted(subtitle.c_str());
                    ImGui::PopStyleColor();
                }
                ImGui::PopStyleColor();
            }
            ImGui::End();

            ImGui::PopStyleVar(4);
            ed::Resume();
        }

        // Preserve the historical hide semantics for the complete subtree: a
        // hidden block leaves one ghost rectangle, not live descendants/widgets.
        return;
    }

    if (widget && gui && gui->p_visible.getValue() && widgetOpen()) {
        const ed::NodeId id = frameId ? frameId : gui->getId();
        const ImVec2 nodePos = ed::GetNodePosition(id);
        const ImVec2 nodeSize = visualNodeSize();
        const ImVec4 padding = ed::GetStyle().NodePadding;

        // m_header_size[1] is maintained in canvas units by the normal node
        // renderer. Remove the bottom padding it carries and use the remaining
        // extent as the widget's canvas-space top edge. The node rectangle
        // itself remains the sole persistent geometry.
        const float widgetTop = std::max(
            nodePos.y + padding.y,
            nodePos.y + static_cast<float>(gui->m_header_size[1]) - padding.w);
        const ImVec2 canvasMin(nodePos.x + padding.x, widgetTop);
        const ImVec2 canvasMax(nodePos.x + nodeSize.x - padding.z,
                               nodePos.y + nodeSize.y - padding.w);

        if (canvasMax.x > canvasMin.x + 4.0f && canvasMax.y > canvasMin.y + 4.0f) {
            // Convert the complete widget rectangle at the canvas boundary.
            // From this point on Dear ImGui sees screen pixels only, so its text,
            // input frames and hit boxes cannot receive different node-editor
            // transforms.
            const ImVec2 screenMin = ed::CanvasToScreen(canvasMin);
            const ImVec2 screenMax = ed::CanvasToScreen(canvasMax);
            const ImVec2 screenSize(std::max(1.0f, screenMax.x - screenMin.x),
                                    std::max(1.0f, screenMax.y - screenMin.y));

            // Capture the active node-editor clip before Suspend(). This is the
            // exact visible canvas rectangle after NodeView's side menu, its
            // preDraw toolbar/menu and the application menu bar have consumed
            // their layout space. A detached ImGui overlay must never extend
            // beyond this rectangle or it can cover/intercept those menus.
            const ImDrawList* canvasDrawList = ImGui::GetWindowDrawList();
            const ImVec2 canvasClipMin = canvasDrawList->GetClipRectMin();
            const ImVec2 canvasClipMax = canvasDrawList->GetClipRectMax();
            const ImVec2 visibleMin(std::max(screenMin.x, canvasClipMin.x),
                                    std::max(screenMin.y, canvasClipMin.y));
            const ImVec2 visibleMax(std::min(screenMax.x, canvasClipMax.x),
                                    std::min(screenMax.y, canvasClipMax.y));

            if (visibleMax.x > visibleMin.x && visibleMax.y > visibleMin.y) {
                const ImVec2 visibleSize(visibleMax.x - visibleMin.x,
                                         visibleMax.y - visibleMin.y);

                // The overlay rectangle is already transformed by CanvasToScreen().
                // Scale widget content in the same direction as the canvas zoom:
                // zooming in enlarges text/controls and zooming out reduces them.
                // Keep this presentation scale separate from persistent DataNode geometry.
                const float canvasWidth = std::max(1.0f, canvasMax.x - canvasMin.x);
                const float contentScale = std::clamp(screenSize.x / canvasWidth,
                                                      0.05f, 8.0f);
                const Vec4f nodeColor = resolveColor
                                            ? resolveColor(view)
                                            : Vec4f(0.3f, 0.3f, 0.3f, 1.0f);

                const ImGuiStyle& style = ImGui::GetStyle();
                const ImVec2 framePadding = style.FramePadding;
                const ImVec2 itemSpacing = style.ItemSpacing;
                const ImVec2 itemInnerSpacing = style.ItemInnerSpacing;

                const std::string overlayName =
                    "##assist_node_widget_overlay_" +
                    std::to_string(static_cast<unsigned long long>(
                        reinterpret_cast<std::uintptr_t>(gui)));

                ed::Suspend();

                // Restrict the actual ImGui window, not only its draw commands.
                // This prevents an off-canvas transparent portion from stealing
                // mouse input from menus. Restore the original content origin in
                // screen space so partial clipping never shifts the widget.
                ImGui::SetNextWindowPos(visibleMin, ImGuiCond_Always);
                ImGui::SetNextWindowSize(visibleSize, ImGuiCond_Always);
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
                ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));
                ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
                ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                                    ImVec2(framePadding.x * contentScale,
                                           framePadding.y * contentScale));
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                                    ImVec2(itemSpacing.x * contentScale,
                                           itemSpacing.y * contentScale));
                ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing,
                                    ImVec2(itemInnerSpacing.x * contentScale,
                                           itemInnerSpacing.y * contentScale));
                ImGui::PushStyleColor(
                    ImGuiCol_WindowBg,
                    ImVec4(nodeColor[0], nodeColor[1], nodeColor[2], 1.0f));

                const ImGuiWindowFlags flags =
                    ImGuiWindowFlags_NoTitleBar |
                    ImGuiWindowFlags_NoResize |
                    ImGuiWindowFlags_NoMove |
                    ImGuiWindowFlags_NoScrollbar |
                    ImGuiWindowFlags_NoScrollWithMouse |
                    ImGuiWindowFlags_NoCollapse |
                    ImGuiWindowFlags_NoSavedSettings |
                    ImGuiWindowFlags_NoNav;

                const bool visible = ImGui::Begin(overlayName.c_str(), nullptr, flags);
                if (visible) {
                    ImGui::SetWindowFontScale(contentScale);
                    ImGui::SetCursorScreenPos(screenMin);
                    widget->drawInRegion(screenSize.x, screenSize.y);
                }
                const bool ownsMouse = ImRect(visibleMin, visibleMax).Contains(ImGui::GetMousePos());
                ImGui::End();

                ImGui::PopStyleColor();
                ImGui::PopStyleVar(7);
                ed::Resume();

                if (ownsMouse)
                    ed::BlockInteractionsForCurrentFrame();
            }
        }
    }

    // Recurse first. Expanded child canvases therefore reconcile their own
    // complete rendered bounds before their parent measures them below.
    const bool showChildren = childrenVisible(NodeEditor::getActiveProjection());
    for (FrameNode* child : children) {
        if (!child) continue;
        if (child->detached || showChildren)
            child->renderWidget(0, view);
    }

    if (contextCanvas && expanded && gui && gui->p_visible.getValue()) {
        // The pre-draw canvas fitting code necessarily works from persistent
        // sizes and intrinsic estimates. Once all children have actually been
        // submitted, use the complete rendered visual rectangles as the
        // authoritative bounds. The backend node itself may intentionally be
        // only header-sized to keep the transparent body click-through.
        const ed::NodeId parentId = frameId ? frameId : gui->getId();
        const ImVec2 parentPos = ed::GetNodePosition(parentId);
        const ImVec2 parentRenderedSize = visualNodeSize();
        Vec2d requiredSize = gui->p_size.getValue();
        requiredSize[0] = std::max(requiredSize[0],
                                   static_cast<double>(parentRenderedSize.x));
        requiredSize[1] = std::max(requiredSize[1],
                                   static_cast<double>(parentRenderedSize.y));

        constexpr double childRightMargin = 12.0;
        constexpr double childBottomMargin = 15.0;
        for (FrameNode* child : children) {
            if (!child || !child->gui || child->detached) continue;
            if (!child->gui->p_visible.getValue()) continue;
            if (!EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), child->domain))
                continue;

            const ed::NodeId childId = child->frameId ? child->frameId
                                                       : child->gui->getId();
            const ImVec2 childPos = ed::GetNodePosition(childId);
            const ImVec2 childSize = child->visualNodeSize();
            if (!std::isfinite(childPos.x) || !std::isfinite(childPos.y)
                || !std::isfinite(childSize.x) || !std::isfinite(childSize.y)
                || childSize.x <= 0.0f || childSize.y <= 0.0f)
                continue;

            const double childRight = static_cast<double>(childPos.x - parentPos.x)
                                      + childSize.x + childRightMargin;
            const double childBottom = static_cast<double>(childPos.y - parentPos.y)
                                       + childSize.y + childBottomMargin;
            requiredSize[0] = std::max(requiredSize[0], childRight);
            requiredSize[1] = std::max(requiredSize[1], childBottom);
        }

        requiredSize[0] = std::ceil(std::max(1.0, requiredSize[0]));
        requiredSize[1] = std::ceil(std::max(1.0, requiredSize[1]));
        const Vec2d persisted = gui->p_size.getValue();
        if (requiredSize[0] > persisted[0] || requiredSize[1] > persisted[1]) {
            // The group background and selection border have already been
            // submitted using the visual extent established by FrameNode::draw().
            // Persist the newly required extent for the NEXT frame only.
            // Updating m_visualNodeSize here would claim that the current frame
            // displayed a larger rectangle than it actually drew, causing
            // overlays, nested-group fitting and selection bounds to disagree.
            gui->p_size.setValue(requiredSize);
            // In particular, do not update the native interactive rectangle:
            // its reduced header-sized bounds deliberately allow child picking.
        }
    }
}

} // namespace assist::visual
