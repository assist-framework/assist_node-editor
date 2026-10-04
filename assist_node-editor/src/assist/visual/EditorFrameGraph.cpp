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

namespace ax {
namespace NodeEditor {
namespace {

struct AssistVisualNodeSize {
    NodeId id = NodeId::Invalid;
    ImVec2 size{0.0f, 0.0f};
};

struct AssistNodeSubmission {
    NodeId id = NodeId::Invalid;
    ImVec2 contentOrigin{0.0f, 0.0f};
    bool visualGroup = false;
    ImVec2 visualSize{0.0f, 0.0f};
};

thread_local std::vector<AssistVisualNodeSize> assistVisualNodeSizes;
thread_local AssistNodeSubmission assistNodeSubmission;

AssistVisualNodeSize* findAssistVisualNodeSize(NodeId id)
{
    auto it = std::find_if(assistVisualNodeSizes.begin(), assistVisualNodeSizes.end(),
                           [id](const AssistVisualNodeSize& entry) { return entry.id == id; });
    return it == assistVisualNodeSizes.end() ? nullptr : &*it;
}

void eraseAssistVisualNodeSize(NodeId id)
{
    assistVisualNodeSizes.erase(
        std::remove_if(assistVisualNodeSizes.begin(), assistVisualNodeSizes.end(),
                       [id](const AssistVisualNodeSize& entry) { return entry.id == id; }),
        assistVisualNodeSizes.end());
}

} // namespace

// Expanded ASSIST blocks deliberately keep two extents:
//   - the visual extent is the complete ChildCanvas rectangle;
//   - the backend extent is reduced after rendering so only the header/top rows
//     participate in node hit testing.
// The visual layers themselves must stay owned by imgui-node-editor so they use
// its canvas transform exactly once and preserve the historical node/group look.
inline void AssistSetVisualNodeSize(NodeId id, ImVec2 size)
{
    if (auto* entry = findAssistVisualNodeSize(id)) {
        entry->size = size;
        return;
    }
    assistVisualNodeSizes.push_back({id, size});
}

inline ImVec2 AssistGetVisualNodeSize(NodeId id)
{
    if (const auto* entry = findAssistVisualNodeSize(id))
        return entry->size;
    return GetNodeSize(id);
}

inline void AssistBeginNode(NodeId id)
{
    // Remove a previous-frame visual-group entry first. If this node is still an
    // expanded canvas, AssistVisualGroup() immediately reinstalls the current
    // complete rectangle. Collapsing therefore cannot retain a stale large size.
    eraseAssistVisualNodeSize(id);
    BeginNode(id);
    assistNodeSubmission.id = id;
    assistNodeSubmission.contentOrigin = ImGui::GetCursorPos();
    assistNodeSubmission.visualGroup = false;
    assistNodeSubmission.visualSize = ImVec2(0.0f, 0.0f);
}

inline void AssistVisualGroup(const ImVec2& size)
{
    if (!assistNodeSubmission.id)
        return;

    assistNodeSubmission.visualGroup = true;
    assistNodeSubmission.visualSize = ImVec2(std::max(1.0f, size.x),
                                              std::max(1.0f, size.y));
    AssistSetVisualNodeSize(assistNodeSubmission.id,
                            assistNodeSubmission.visualSize);

    // Keep the native Group() call. It records the full group bounds and lets
    // imgui-node-editor render NodeBg + translucent GroupBg + GroupBorder in its
    // own canvas coordinate system. Do not replace this with screen-space
    // ImDrawList primitives: those coordinates are transformed a second time by
    // the editor and make the rectangle depend incorrectly on zoom.
    Group(assistNodeSubmission.visualSize);
}

inline void AssistEndNode()
{
    const AssistNodeSubmission submission = assistNodeSubmission;
    ImVec2 interactiveSize(0.0f, 0.0f);
    if (submission.visualGroup && submission.id) {
        // Capture the header/top-content hit height while the node content window
        // is still active. Crucially, keep the full bounds until EndNode(): the
        // native renderer must see the same full rectangle for NodeBg and GroupBg.
        const ImVec2 cursor = ImGui::GetCursorPos();
        const ImVec4 padding = GetStyle().NodePadding;
        const float contentHeight = std::max(
            1.0f,
            cursor.y - submission.contentOrigin.y + padding.y + padding.w);
        interactiveSize = ImVec2(
            std::max(1.0f, submission.visualSize.x),
            std::min(std::max(1.0f, submission.visualSize.y), contentHeight));
    }

    // Native EndNode() draws the complete node/group visuals using the canvas
    // transform. Only after that draw is complete do we shrink m_Bounds for the
    // later ProcessInteractions() pass. m_GroupBounds remains the full visual
    // rectangle, while ASSIST size queries use AssistGetVisualNodeSize().
    EndNode();

    if (submission.visualGroup && submission.id) {
        SetNodeSize(submission.id, interactiveSize);
        AssistSetVisualNodeSize(submission.id, submission.visualSize);
    }

    assistNodeSubmission = {};
}

} // namespace NodeEditor
} // namespace ax

// Keep the large renderer byte-for-byte identical while replacing only the
// obsolete no-op widget overlay hook and the expanded-context Group() call.
// The Group wrapper still delegates visual rendering to imgui-node-editor; only
// the post-render interaction extent is reduced for click-through block bodies.
#define renderWidget renderWidgetLegacyNoop
#define PushClipRect PushLegacyInlineWidgetClipRect
#define BeginNode AssistBeginNode
#define EndNode AssistEndNode
#define Group AssistVisualGroup
#define GetNodeSize AssistGetVisualNodeSize
#include "EditorFrameGraphImplementation.h"
#undef GetNodeSize
#undef Group
#undef EndNode
#undef BeginNode
#undef PushClipRect
#undef renderWidget

namespace assist::visual {

void FrameNode::renderWidget(int /*tabsY*/, BaseNodeViewer* view) const {
    if (widget && gui && gui->p_visible.getValue() && widgetOpen()) {
        const ed::NodeId id = frameId ? frameId : gui->getId();
        const ImVec2 nodePos = ed::GetNodePosition(id);
        const ImVec2 nodeSize = ed::AssistGetVisualNodeSize(id);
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

            // The overlay rectangle is already transformed by CanvasToScreen().
            // The visual widget content follows the inverse ratio requested by
            // the editor interaction: zooming the canvas in enlarges the widget
            // content, zooming out reduces it. Keep this presentation scale
            // completely separate from the persistent DataNode geometry.
            const float canvasWidth = std::max(1.0f, canvasMax.x - canvasMin.x);
            const float contentScale = std::clamp(canvasWidth / screenSize.x,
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

            ImGui::SetNextWindowPos(screenMin, ImGuiCond_Always);
            ImGui::SetNextWindowSize(screenSize, ImGuiCond_Always);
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
                const ImVec2 available = ImGui::GetContentRegionAvail();
                widget->drawInRegion(std::max(1.0f, available.x),
                                     std::max(1.0f, available.y));
            }
            const bool ownsMouse = ImRect(screenMin, screenMax).Contains(ImGui::GetMousePos());
            ImGui::End();

            ImGui::PopStyleColor();
            ImGui::PopStyleVar(7);
            ed::Resume();

            if (ownsMouse)
                ed::BlockInteractionsForCurrentFrame();
        }
    }

    // Recurse first. Expanded child canvases therefore reconcile their own
    // complete rendered bounds before their parent measures them below.
    const bool showChildren = !expandable || expanded || taskProjectionKeepsChildrenVisible();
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
        const ImVec2 parentRenderedSize = ed::AssistGetVisualNodeSize(parentId);
        Vec2d requiredSize = gui->p_size.getValue();
        requiredSize[0] = std::max(requiredSize[0],
                                   static_cast<double>(parentRenderedSize.x));
        requiredSize[1] = std::max(requiredSize[1],
                                   static_cast<double>(parentRenderedSize.y));

        constexpr double childRightMargin = 40.0;
        constexpr double childBottomMargin = 15.0;
        for (FrameNode* child : children) {
            if (!child || !child->gui || child->detached) continue;
            if (!child->gui->p_visible.getValue()) continue;
            if (!EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), child->domain))
                continue;

            const ed::NodeId childId = child->frameId ? child->frameId
                                                       : child->gui->getId();
            const ImVec2 childPos = ed::GetNodePosition(childId);
            const ImVec2 childSize = ed::AssistGetVisualNodeSize(childId);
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
            gui->p_size.setValue(requiredSize);
            // Update only ASSIST's visual bounds. Never enlarge the backend node
            // here: doing so would make the transparent body steal clicks again.
            ed::AssistSetVisualNodeSize(
                parentId,
                ImVec2(static_cast<float>(requiredSize[0]),
                       static_cast<float>(requiredSize[1])));
        }
    }
}

} // namespace assist::visual