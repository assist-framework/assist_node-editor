#include <node-editor.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace ax::NodeEditor {

namespace {

template<class Id>
uintptr_t key(Id id) { return id.Get(); }

float distanceToSegment(const ImVec2& p, const ImVec2& a, const ImVec2& b) {
    const ImVec2 ab{b.x-a.x, b.y-a.y};
    const ImVec2 ap{p.x-a.x, p.y-a.y};
    const float d = ab.x*ab.x + ab.y*ab.y;
    if (d <= 1e-6f) return std::hypot(ap.x, ap.y);
    const float t = std::clamp((ap.x*ab.x + ap.y*ab.y) / d, 0.0f, 1.0f);
    const ImVec2 q{a.x + t*ab.x, a.y + t*ab.y};
    return std::hypot(p.x-q.x, p.y-q.y);
}

ImVec2 cubicBezier(const ImVec2& p0, const ImVec2& p1,
                   const ImVec2& p2, const ImVec2& p3, float t) {
    const float u = 1.0f - t;
    const float uu = u*u, tt = t*t;
    return {
        uu*u*p0.x + 3.0f*uu*t*p1.x + 3.0f*u*tt*p2.x + tt*t*p3.x,
        uu*u*p0.y + 3.0f*uu*t*p1.y + 3.0f*u*tt*p2.y + tt*t*p3.y
    };
}

float distanceToBezier(const ImVec2& p, const ImVec2& p0, const ImVec2& p1,
                       const ImVec2& p2, const ImVec2& p3) {
    // Interaction geometry follows the same cubic curve that is rendered.
    // Sampling is deliberately fixed/deterministic: this is hit-testing, not
    // tessellation, and 24 segments is comfortably below a pixel at normal
    // editor link lengths while keeping event handling cheap.
    constexpr int samples = 24;
    float best = std::numeric_limits<float>::infinity();
    ImVec2 previous = p0;
    for (int i = 1; i <= samples; ++i) {
        const ImVec2 current = cubicBezier(p0, p1, p2, p3,
                                           static_cast<float>(i) / samples);
        best = std::min(best, distanceToSegment(p, previous, current));
        previous = current;
    }
    return best;
}

ImU32 colorU32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }

// Visual pin glyphs sit a touch above the ImGui item centre in ASSIST. Keep
// link endpoints aligned with the perceived glyph centre rather than the raw
// item rectangle centre. The offset is expressed in logical canvas units.
constexpr float LINK_ANCHOR_Y_OFFSET = -1.75f;

// Shared by wheel zoom, fit-to-content and camera restoration.
constexpr float MIN_CANVAS_ZOOM = 0.10f;
constexpr float MAX_CANVAS_ZOOM = 2.50f;


void addRectCompat(ImDrawList* list, const ImVec2& a, const ImVec2& b, ImU32 color,
                   float rounding, ImDrawFlags flags, float thickness) {
#if IMGUI_VERSION_NUM >= 19208
    list->AddRect(a, b, color, rounding, thickness, flags);
#else
    list->AddRect(a, b, color, rounding, flags, thickness);
#endif
}

struct LinkPath {
    ImVec2 p0{}, q0{}, c1{}, c2{}, q3{}, p3{};
};

LinkPath makeLinkPath(const ImVec2& p0, PinKind startKind,
                      const ImVec2& p3, PinKind endKind, float zoom,
                      const ImRect* startNode = nullptr,
                      const ImRect* endNode = nullptr) {
    // The first and last segments are intentionally straight and long enough to
    // clear their owning node before the curve starts.  This is a cheap, stable
    // routing rule that removes the most distracting node/link collisions without
    // introducing a global graph router or changing persistent geometry.
    const float lead = std::max(18.0f, 24.0f * zoom);
    const float clearance = std::max(8.0f, 10.0f * zoom);
    const float startSign = startKind == PinKind::Output ? 1.0f : -1.0f;
    const float endSign   = endKind   == PinKind::Input  ? -1.0f : 1.0f;
    LinkPath path;
    path.p0 = p0;
    path.p3 = p3;
    path.q0 = {p0.x + startSign * lead, p0.y};
    path.q3 = {p3.x + endSign * lead, p3.y};

    if (startNode) {
        const float outside = startSign > 0.0f ? startNode->Max.x + clearance
                                               : startNode->Min.x - clearance;
        path.q0.x = startSign > 0.0f ? std::max(path.q0.x, outside)
                                     : std::min(path.q0.x, outside);
    }
    if (endNode) {
        const float outside = endSign > 0.0f ? endNode->Max.x + clearance
                                             : endNode->Min.x - clearance;
        path.q3.x = endSign > 0.0f ? std::max(path.q3.x, outside)
                                   : std::min(path.q3.x, outside);
    }

    const float dx = std::abs(path.q3.x - path.q0.x);
    const float dy = std::abs(path.q3.y - path.q0.y);
    // A little more horizontal strength for links that have to change rows keeps
    // them away from the node shoulders and makes dense SOFA trees easier to read.
    const float bend = std::max(40.0f * zoom, std::max(dx * 0.45f, dy * 0.22f));
    path.c1 = {path.q0.x + startSign * bend, path.q0.y};
    path.c2 = {path.q3.x + endSign * bend, path.q3.y};
    return path;
}

float distanceToLinkPath(const ImVec2& p, const LinkPath& path) {
    return std::min({distanceToSegment(p, path.p0, path.q0),
                     distanceToBezier(p, path.q0, path.c1, path.c2, path.q3),
                     distanceToSegment(p, path.q3, path.p3)});
}

void drawLinkPath(ImDrawList* list, const LinkPath& path, ImU32 color, float thickness) {
    list->AddLine(path.p0, path.q0, color, thickness);
    list->AddBezierCubic(path.q0, path.c1, path.c2, path.q3, color, thickness);
    list->AddLine(path.q3, path.p3, color, thickness);
}

ImVec2 linkDepartureProbe(const LinkPath& path, bool fromStart, float distance) {
    // Sample the *actual* routed poly-bezier at a fixed arc length.  This is the
    // geometric quantity a user perceives as "this cable drops faster".  A far
    // endpoint therefore has less authority than a close endpoint unless its
    // visible curve already bends strongly near the source.
    std::array<ImVec2, 35> points{};
    std::size_t count = 0;
    points[count++] = path.p0;
    points[count++] = path.q0;
    for (int i = 1; i <= 32; ++i)
        points[count++] = cubicBezier(path.q0, path.c1, path.c2, path.q3,
                                      static_cast<float>(i) / 32.0f);
    points[count++] = path.p3;

    auto lerp = [](const ImVec2& a, const ImVec2& b, float t) {
        return ImVec2(a.x + (b.x-a.x)*t, a.y + (b.y-a.y)*t);
    };
    distance = std::max(0.0f, distance);
    float travelled = 0.0f;
    if (fromStart) {
        for (std::size_t i = 1; i < count; ++i) {
            const float len = std::hypot(points[i].x-points[i-1].x,
                                         points[i].y-points[i-1].y);
            if (travelled + len >= distance && len > 1e-6f)
                return lerp(points[i-1], points[i], (distance-travelled)/len);
            travelled += len;
        }
        return points[count-1];
    }
    for (std::size_t i = count-1; i > 0; --i) {
        const float len = std::hypot(points[i].x-points[i-1].x,
                                     points[i].y-points[i-1].y);
        if (travelled + len >= distance && len > 1e-6f)
            return lerp(points[i], points[i-1], (distance-travelled)/len);
        travelled += len;
    }
    return points[0];
}

} // namespace

namespace Detail {

struct EditorContext::Impl {
    Config config{};
    Style style{};

    std::unordered_map<uintptr_t, std::unique_ptr<Node>> nodes;
    std::unordered_map<uintptr_t, std::unique_ptr<Pin>> pins;
    std::unordered_map<uintptr_t, std::unique_ptr<Link>> links;
    std::unordered_map<uintptr_t, std::unique_ptr<Object>> objects;
    std::vector<Node*> orderedNodes;
    std::uint64_t submitCounter = 0;

    Node* currentNode = nullptr;
    Pin* currentPin = nullptr;
    ImVec2 pinBeginScreen{0,0};
    ImVec2 nodeContentStartScreen{0,0};
    ImVec2 nodeContentStartCursor{0,0};
    int nodeVertexStart = -1;
    // Scissor is temporarily inverse-transformed during node-local ImGui layout.
    bool nodeLogicalClipActive = false;
    int nodeClipCommandStart = -1;
    ImVec4 nodePhysicalClip{};
    ImVec2 savedMousePos{0,0};
    bool mouseRemappedForNode = false;
    ImVec2 explicitGroupSize{0,0};
    bool groupSizeRequested = false;

    bool active = false;
    bool suspended = false;
    bool channelsSplit = false;
    ImDrawList* drawList = nullptr;
    ImVec2 canvasOriginScreen{0,0};
    ImVec2 canvasSize{0,0};
    // Keep camera translation precise for remote nodes and high magnification.
    // Round to ImVec2 only at the actual ImGui rendering boundary.
    struct PreciseVec2 { double x = 0.0, y = 0.0; };
    PreciseVec2 pan{};
    float zoom = 1.0f;
    float zoomTarget = 1.0f;
    bool zoomAnimating = false;
    ImVec2 zoomAnchorScreen{0,0};
    PreciseVec2 zoomAnchorCanvas{};

    NodeId hoveredNode{};
    PinId hoveredPin{};
    LinkId hoveredLink{};
    NodeId doubleNode{};
    PinId doublePin{};
    LinkId doubleLink{};
    bool backgroundClicked = false;
    bool backgroundDoubleClicked = false;
    ImGuiMouseButton backgroundClickButton = ImGuiMouseButton_Left;
    ImGuiMouseButton backgroundDoubleClickButton = ImGuiMouseButton_Left;

    bool selectionChanged = false;
    bool shortcutsEnabled = true;

    bool dragging = false;
    bool resizing = false;
    // Ctrl-click toggling is committed on release so Ctrl-drag keeps the node in
    // the drag set and remains compatible with ASSIST's grouping gesture.
    Node* ctrlToggleNode = nullptr;
    // When a multi-selection is clicked without moving, collapse it to the
    // clicked node on release. If the pointer moves, retain the complete set
    // and translate all selected nodes together.
    Node* plainClickCollapseNode = nullptr;
    ImVec2 dragPressScreen{0,0};
    bool dragMoved = false;

    // Background drag selection (marquee).  Keep it in canvas coordinates so
    // it remains stable under pan/zoom and can be tested directly against the
    // logical node rectangles.
    bool boxSelecting = false;
    bool boxSelectionMoved = false;
    ImVec2 boxSelectionStartCanvas{0,0};
    ImVec2 boxSelectionCurrentCanvas{0,0};
    std::unordered_set<uintptr_t> boxSelectionBase;

    ImVec2 lastMouseCanvas{0,0};
    Node* resizeNode = nullptr;
    DragAction dragAction;
    SizeAction sizeAction;
    EditorAction* currentAction = nullptr;
    // Drag/resize actions remain queryable through the mouse-release frame so
    // ASSIST can commit grouping/ungrouping and history transactions. They are
    // retired at the next Begin(), not immediately on mouse-up.
    bool actionReleasePending = false;

    PinId linkDragStart{};
    // Candidate is intentionally sticky during a drag. Normal pin hover uses a
    // compact hit box, but a connection should not flicker when the cursor sits
    // on the edge of an icon or moves by one pixel between frames.
    PinId linkDragCandidate{};
    ImVec2 linkDragStartScreen{0,0};
    bool linkDragMoved = false;
    PinId pendingNewStart{};
    PinId pendingNewEnd{};
    bool newLinkPending = false;
    bool createQueryActive = false;
    bool linkDragReleased = false;
    bool interactionsProcessed = false;

    // Right-button navigation is intentionally separated from context menus:
    // a drag pans the canvas, a click/release without movement opens the menu.
    bool rightButtonDown = false;
    bool rightPanning = false;
    ImVec2 rightPressScreen{0,0};
    NodeId rightPressNode{};
    PinId rightPressPin{};
    LinkId rightPressLink{};
    bool rightPressBackground = false;

    // Create-preview feedback is set by AcceptNewItem/RejectNewItem after the
    // application has evaluated socket compatibility.
    ImVec4 createPreviewColor{0.86f,0.86f,0.86f,0.86f};
    float createPreviewThickness = 2.0f;
    bool interactionBlockedThisFrame = false;

    // Resize cursor/action state. Bit 0/1/2/3 = left/top/right/bottom.
    int resizeEdges = 0;

    std::vector<LinkId> deleteLinks;
    std::vector<NodeId> deleteNodes;
    std::size_t deleteLinkCursor = 0;
    std::size_t deleteNodeCursor = 0;
    LinkId queriedDeleteLink{};
    NodeId queriedDeleteNode{};

    NodeId contextNode{};
    PinId contextPin{};
    LinkId contextLink{};
    bool contextBackground = false;

    struct ColorBackup { StyleColor index; ImVec4 value; };
    struct VarBackup {
        StyleVar index;
        ImVec4 value4{0,0,0,0};
        float value = 0.0f;
        int kind = 0; // 1=float, 2=vec2, 4=vec4
    };
    std::vector<ColorBackup> colorStack;
    std::vector<VarBackup> varStack;

    Node* ensureNode(NodeId id) {
        auto& ptr = nodes[key(id)];
        if (!ptr) {
            ptr = std::make_unique<Node>(id);
            orderedNodes.push_back(ptr.get());
            auto object = std::make_unique<Object>();
            object->m_Node = ptr.get();
            objects[key(id)] = std::move(object);
        }
        return ptr.get();
    }
    Pin* ensurePin(PinId id) {
        auto& ptr = pins[key(id)];
        if (!ptr) ptr = std::make_unique<Pin>(id);
        return ptr.get();
    }
    Link* ensureLink(LinkId id) {
        auto& ptr = links[key(id)];
        if (!ptr) ptr = std::make_unique<Link>(id);
        return ptr.get();
    }

    void bringToFront(Node* node) {
        if (!node || node->m_Invisible) return;
        float maxZ = node->effectiveZ();
        for (const auto& [_, candidate] : nodes)
            if (candidate && candidate->m_IsLive && !candidate->m_Invisible)
                maxZ = std::max(maxZ, candidate->effectiveZ());
        // Keep a small gap so descendants (base Z = parent + 1) remain ordered
        // while a selected peer clearly moves above the previous front node.
        const float target = maxZ + 4.0f;
        node->m_UserZBias = std::max(node->m_UserZBias, target - node->m_Z);
    }

    ImVec2 toScreen(const ImVec2& p) const {
        return {static_cast<float>(static_cast<double>(canvasOriginScreen.x) + pan.x
                                   + static_cast<double>(p.x) * zoom),
                static_cast<float>(static_cast<double>(canvasOriginScreen.y) + pan.y
                                   + static_cast<double>(p.y) * zoom)};
    }
    PreciseVec2 toCanvasPrecise(const ImVec2& p) const {
        const double scale = std::max(static_cast<double>(zoom), 1e-6);
        return {(static_cast<double>(p.x) - canvasOriginScreen.x - pan.x) / scale,
                (static_cast<double>(p.y) - canvasOriginScreen.y - pan.y) / scale};
    }
    ImVec2 toCanvas(const ImVec2& p) const {
        const PreciseVec2 value = toCanvasPrecise(p);
        return {static_cast<float>(value.x), static_cast<float>(value.y)};
    }

    // Dear ImGui's ItemSize() truncates each subsequent row to an integer
    // screen coordinate. Starting its layout at a fractional canvas origin
    // makes the fractional part leak into each pin's canvas-space position
    // during animated zoom. Use a pixel-aligned *layout* origin, but retain
    // nodeContentStartScreen as the exact projected origin for drawing.
    ImVec2 nodeLayoutOrigin() const {
        return {std::floor(nodeContentStartScreen.x),
                std::floor(nodeContentStartScreen.y)};
    }
    ImVec2 localScreenToCanvas(const ImVec2& screen) const {
        if (!currentNode) return toCanvas(screen);
        const auto& p = style.NodePadding;
        const ImVec2 layout = nodeLayoutOrigin();
        return {currentNode->m_Position.x + p.x + (screen.x - layout.x),
                currentNode->m_Position.y + p.y + (screen.y - layout.y)};
    }

    PinId findConnectionCandidate(PinId source, const ImVec2& mouseScreen, bool requireLive = true) const {
        PinId best{};
        float bestDistance = std::numeric_limits<float>::infinity();
        // Keep the snapping radius in screen pixels so connection behavior feels
        // identical at every zoom level. It is deliberately larger than the
        // ordinary hover hit box, but small enough not to jump across rows.
        constexpr float snapRadius = 24.0f;
        const Node* topOpaque = topNodeAt(toCanvas(mouseScreen), requireLive, true);
        for (const auto& entry : pins) {
            const auto* pin = entry.second.get();
            if (!pin || pin->m_ID == source || (requireLive && !pin->m_IsLive) || !pin->m_Node) continue;
            if (topOpaque && pin->m_Node != topOpaque && visuallyAbove(topOpaque, pin->m_Node))
                continue;
            const ImVec2 center = toScreen(pin->m_Pivot.GetCenter());
            const float dx = center.x - mouseScreen.x;
            const float dy = center.y - mouseScreen.y;
            const float distance = std::sqrt(dx*dx + dy*dy);
            if (distance <= snapRadius && distance < bestDistance) {
                bestDistance = distance;
                best = pin->m_ID;
            }
        }
        return best;
    }

    bool visuallyAbove(const Node* a, const Node* b) const {
        if (!a) return false;
        if (!b) return true;
        const float az = a->effectiveZ();
        const float bz = b->effectiveZ();
        if (std::abs(az-bz) > 1e-5f)
            return az > bz;
        if (a->m_SubmitOrder != b->m_SubmitOrder)
            return a->m_SubmitOrder > b->m_SubmitOrder;
        const float areaA = std::max(0.0f, a->m_Rect.GetWidth()) * std::max(0.0f, a->m_Rect.GetHeight());
        const float areaB = std::max(0.0f, b->m_Rect.GetWidth()) * std::max(0.0f, b->m_Rect.GetHeight());
        return areaA < areaB;
    }

    Node* topNodeAt(const ImVec2& mouseCanvas, bool requireLive, bool opaqueOnly = false) const {
        Node* best = nullptr;
        for (Node* node : orderedNodes) {
            if (!node || node->m_Invisible || (requireLive && !node->m_IsLive))
                continue;
            if (opaqueOnly && node->m_IsGroup)
                continue;
            if (!node->m_Rect.Contains(mouseCanvas))
                continue;
            if (!best || visuallyAbove(node, best))
                best = node;
        }
        return best;
    }

    bool keepStickyConnectionCandidate(PinId candidate, const ImVec2& mouseScreen, bool requireLive = true) const {
        if (!candidate) return false;
        auto it = pins.find(key(candidate));
        if (it == pins.end() || !it->second || (requireLive && !it->second->m_IsLive)) return false;
        const Pin* pin = it->second.get();
        const Node* topOpaque = topNodeAt(toCanvas(mouseScreen), requireLive, true);
        if (topOpaque && pin->m_Node && pin->m_Node != topOpaque && visuallyAbove(topOpaque, pin->m_Node))
            return false;
        const ImVec2 center = toScreen(pin->m_Pivot.GetCenter());
        const float dx = center.x - mouseScreen.x;
        const float dy = center.y - mouseScreen.y;
        // Hysteresis: acquiring a target uses 24 px, losing it requires moving
        // farther away. This removes target flicker at pin boundaries.
        return dx*dx + dy*dy <= 34.0f*34.0f;
    }

    void refreshHoverTargets(bool requireLive = true) {
        const ImVec2 mouseCanvas = toCanvas(ImGui::GetMousePos());
        hoveredPin = {};
        hoveredNode = {};
        hoveredLink = {};

        // Interaction priority remains pin -> link -> node, but it must obey the
        // same painter's order as the visible canvas. An ordinary node body is
        // opaque: it hides pins and links below it. Expanded groups remain
        // deliberately non-occluding/click-through.
        Node* topOpaque = topNodeAt(mouseCanvas, requireLive, true);
        float bestPinZ = -std::numeric_limits<float>::infinity();
        std::uint64_t bestPinSubmit = 0;
        for (auto& [_, pin] : pins) {
            if ((requireLive && !pin->m_IsLive) || !pin->m_Node) continue;
            if (topOpaque && pin->m_Node != topOpaque && visuallyAbove(topOpaque, pin->m_Node))
                continue;
            const ImRect& hit = pin->m_HitRect.GetWidth() > 0.0f && pin->m_HitRect.GetHeight() > 0.0f
                                    ? pin->m_HitRect : pin->m_Pivot;
            if (!hit.Contains(mouseCanvas)) continue;
            const float pinZ = pin->m_Node->effectiveZ();
            const std::uint64_t submit = pin->m_Node->m_SubmitOrder;
            if (pinZ > bestPinZ
                || (std::abs(pinZ-bestPinZ) <= 1e-5f && submit >= bestPinSubmit)) {
                bestPinZ = pinZ;
                bestPinSubmit = submit;
                hoveredPin = pin->m_ID;
            }
        }

        if (!hoveredPin && !topOpaque) {
            const ImVec2 mouse = ImGui::GetMousePos();
            float bestDistance = std::numeric_limits<float>::infinity();
            for (auto& [_, link] : links) {
                if ((requireLive && !link->m_IsLive) || !link->m_StartPin || !link->m_EndPin) continue;
                ImVec2 p0 = toScreen(link->m_StartPin->m_Pivot.GetCenter());
                ImVec2 p3 = toScreen(link->m_EndPin->m_Pivot.GetCenter());
                p0.y += LINK_ANCHOR_Y_OFFSET * zoom;
                p3.y += LINK_ANCHOR_Y_OFFSET * zoom;
                ImRect startBounds{}, endBounds{};
                const ImRect* startPtr = nullptr;
                const ImRect* endPtr = nullptr;
                if (link->m_StartPin->m_Node) {
                    startBounds = ImRect(toScreen(link->m_StartPin->m_Node->m_Rect.Min),
                                         toScreen(link->m_StartPin->m_Node->m_Rect.Max));
                    startPtr = &startBounds;
                }
                if (link->m_EndPin->m_Node) {
                    endBounds = ImRect(toScreen(link->m_EndPin->m_Node->m_Rect.Min),
                                       toScreen(link->m_EndPin->m_Node->m_Rect.Max));
                    endPtr = &endBounds;
                }
                const LinkPath path = makeLinkPath(p0, link->m_StartPin->m_Kind,
                                                   p3, link->m_EndPin->m_Kind, zoom,
                                                   startPtr, endPtr);
                const float d = distanceToLinkPath(mouse, path);
                if (d <= std::max(6.0f, link->m_Thickness * zoom + 4.0f) && d < bestDistance) {
                    bestDistance = d;
                    hoveredLink = link->m_ID;
                }
            }
        }

        if (!hoveredPin && !hoveredLink)
            if (Node* node = topNodeAt(mouseCanvas, requireLive))
                hoveredNode = node->m_ID;
    }
};

void Object::UpdateDrag(const ImVec2& delta) {
    if (m_Node) {
        m_Node->m_Position.x += delta.x;
        m_Node->m_Position.y += delta.y;
        m_Node->m_Rect.Translate(delta);
    }
}

EditorContext::EditorContext(const Config* config) : m_Impl(new Impl) {
    if (config) m_Impl->config = *config;
}
EditorContext::~EditorContext() { delete m_Impl; }

Node* EditorContext::FindNode(NodeId id) {
    auto it = m_Impl->nodes.find(key(id)); return it == m_Impl->nodes.end() ? nullptr : it->second.get();
}
Pin* EditorContext::FindPin(PinId id) {
    auto it = m_Impl->pins.find(key(id)); return it == m_Impl->pins.end() ? nullptr : it->second.get();
}
Link* EditorContext::FindLink(LinkId id) {
    auto it = m_Impl->links.find(key(id)); return it == m_Impl->links.end() ? nullptr : it->second.get();
}
void EditorContext::FindLinksForNode(NodeId id, std::vector<Link*>& out) {
    out.clear();
    for (auto& [_, link] : m_Impl->links) {
        if (!link->m_IsLive || !link->m_StartPin || !link->m_EndPin) continue;
        if ((link->m_StartPin->m_Node && link->m_StartPin->m_Node->m_ID == id) ||
            (link->m_EndPin->m_Node && link->m_EndPin->m_Node->m_ID == id)) out.push_back(link.get());
    }
}
EditorAction* EditorContext::GetCurrentAction() { return m_Impl->currentAction; }
int EditorContext::CountLiveNodes() const {
    int n=0; for (auto& [_, v] : m_Impl->nodes) if (v->m_IsLive) ++n; return n;
}
int EditorContext::CountLivePins() const {
    int n=0; for (auto& [_, v] : m_Impl->pins) if (v->m_IsLive) ++n; return n;
}

void EditorContext::NavigateTo(const ImRect& bounds, bool zoomIn, float) {
    if (bounds.GetWidth() <= 0 || bounds.GetHeight() <= 0) return;

    // Fit means fit: the historical custom backend only centered the bounds,
    // which made context changes leave most nodes outside the viewport.  Leave
    // a small screen-space margin and compute the logical zoom from the complete
    // visible bounds.
    if (zoomIn && m_Impl->canvasSize.x > 1.0f && m_Impl->canvasSize.y > 1.0f) {
        constexpr float margin = 72.0f;
        const float availableX = std::max(1.0f, m_Impl->canvasSize.x - 2.0f * margin);
        const float availableY = std::max(1.0f, m_Impl->canvasSize.y - 2.0f * margin);
        const float fitZoom = std::min(availableX / std::max(1.0f, bounds.GetWidth()),
                                       availableY / std::max(1.0f, bounds.GetHeight()));
        m_Impl->zoom = std::clamp(fitZoom, MIN_CANVAS_ZOOM, MAX_CANVAS_ZOOM);
        m_Impl->zoomTarget = m_Impl->zoom;
        m_Impl->zoomAnimating = false;
    }

    const ImVec2 center = bounds.GetCenter();
    const ImVec2 viewportCenter{m_Impl->canvasSize.x * 0.5f, m_Impl->canvasSize.y * 0.5f};
    m_Impl->pan = {static_cast<double>(viewportCenter.x) - static_cast<double>(center.x) * m_Impl->zoom,
                   static_cast<double>(viewportCenter.y) - static_cast<double>(center.y) * m_Impl->zoom};
}

} // namespace Detail

static EditorContext* g_Current = nullptr;

Style::Style() {
    Colors[StyleColor_Bg] = ImVec4(0.11f,0.11f,0.11f,1.0f);
    Colors[StyleColor_Grid] = ImVec4(0.2f,0.2f,0.2f,0.4f);
    Colors[StyleColor_NodeBg] = ImVec4(0.18f,0.18f,0.18f,1.0f);
    Colors[StyleColor_NodeBorder] = ImVec4(0.45f,0.45f,0.45f,1.0f);
    Colors[StyleColor_HovNodeBorder] = ImVec4(0.75f,0.75f,0.75f,1.0f);
    Colors[StyleColor_SelNodeBorder] = ImVec4(0.25f,0.65f,1.0f,1.0f);
    Colors[StyleColor_NodeSelRect] = ImVec4(0.25f,0.65f,1.0f,0.12f);
    Colors[StyleColor_NodeSelRectBorder] = ImVec4(0.25f,0.65f,1.0f,0.8f);
    Colors[StyleColor_HovLinkBorder] = ImVec4(1,1,1,0.8f);
    Colors[StyleColor_SelLinkBorder] = ImVec4(0.25f,0.65f,1.0f,1.0f);
    Colors[StyleColor_HighlightLinkBorder] = ImVec4(1,1,1,1);
    Colors[StyleColor_LinkSelRect] = ImVec4(0.25f,0.65f,1.0f,0.12f);
    Colors[StyleColor_LinkSelRectBorder] = ImVec4(0.25f,0.65f,1.0f,0.8f);
    Colors[StyleColor_PinRect] = ImVec4(1,1,1,0.08f);
    Colors[StyleColor_PinRectBorder] = ImVec4(1,1,1,0.25f);
    Colors[StyleColor_Flow] = ImVec4(1,1,1,1);
    Colors[StyleColor_FlowMarker] = ImVec4(1,1,1,1);
    Colors[StyleColor_GroupBg] = ImVec4(0.12f,0.12f,0.12f,0.45f);
    Colors[StyleColor_GroupBorder] = ImVec4(0.45f,0.45f,0.45f,0.8f);
}

void SetCurrentEditor(EditorContext* ctx) { g_Current = ctx; }
EditorContext* GetCurrentEditor() { return g_Current; }
EditorContext* CreateEditor(const Config* config) { return new EditorContext(config); }
void DestroyEditor(EditorContext* ctx) { if (g_Current == ctx) g_Current = nullptr; delete ctx; }
const Config& GetConfig(EditorContext* ctx) {
    static Config fallback{}; if (!ctx) ctx = g_Current; return ctx ? ctx->m_Impl->config : fallback;
}
Style& GetStyle() { static Style fallback; return g_Current ? g_Current->m_Impl->style : fallback; }

const char* GetStyleColorName(StyleColor i) {
    static const char* names[] = {"Bg","Grid","NodeBg","NodeBorder","HoveredNodeBorder","SelectedNodeBorder",
        "NodeSelRect","NodeSelRectBorder","HoveredLinkBorder","SelectedLinkBorder","HighlightLinkBorder",
        "LinkSelRect","LinkSelRectBorder","PinRect","PinRectBorder","Flow","FlowMarker","GroupBg","GroupBorder"};
    return (i >= 0 && i < StyleColor_Count) ? names[i] : "Unknown";
}

void PushStyleColor(StyleColor i, const ImVec4& value) {
    if (!g_Current) return;
    auto& impl=*g_Current->m_Impl;
    impl.colorStack.push_back({i, impl.style.Colors[i]}); impl.style.Colors[i]=value;
}
void PopStyleColor(int count) {
    if (!g_Current) return;
    auto& impl=*g_Current->m_Impl;
    while (count-- > 0 && !impl.colorStack.empty()) { auto b=impl.colorStack.back(); impl.colorStack.pop_back(); impl.style.Colors[b.index]=b.value; }
}

static void pushVarFloat(StyleVar i, float v) {
    if (!g_Current) return;
    auto& impl=*g_Current->m_Impl; auto& s=impl.style; Detail::EditorContext::Impl::VarBackup b{}; b.index=i; b.kind=1;
    switch(i) {
    case StyleVar_NodeRounding: b.value=s.NodeRounding; s.NodeRounding=v; break;
    case StyleVar_NodeBorderWidth: b.value=s.NodeBorderWidth; s.NodeBorderWidth=v; break;
    case StyleVar_HoveredNodeBorderWidth: b.value=s.HoveredNodeBorderWidth; s.HoveredNodeBorderWidth=v; break;
    case StyleVar_SelectedNodeBorderWidth: b.value=s.SelectedNodeBorderWidth; s.SelectedNodeBorderWidth=v; break;
    case StyleVar_PinRounding: b.value=s.PinRounding; s.PinRounding=v; break;
    case StyleVar_PinBorderWidth: b.value=s.PinBorderWidth; s.PinBorderWidth=v; break;
    case StyleVar_LinkStrength: b.value=s.LinkStrength; s.LinkStrength=v; break;
    case StyleVar_ScrollDuration: b.value=s.ScrollDuration; s.ScrollDuration=v; break;
    case StyleVar_FlowMarkerDistance: b.value=s.FlowMarkerDistance; s.FlowMarkerDistance=v; break;
    case StyleVar_FlowSpeed: b.value=s.FlowSpeed; s.FlowSpeed=v; break;
    case StyleVar_FlowDuration: b.value=s.FlowDuration; s.FlowDuration=v; break;
    case StyleVar_PinCorners: b.value=s.PinCorners; s.PinCorners=v; break;
    case StyleVar_PinRadius: b.value=s.PinRadius; s.PinRadius=v; break;
    case StyleVar_PinArrowSize: b.value=s.PinArrowSize; s.PinArrowSize=v; break;
    case StyleVar_PinArrowWidth: b.value=s.PinArrowWidth; s.PinArrowWidth=v; break;
    case StyleVar_GroupRounding: b.value=s.GroupRounding; s.GroupRounding=v; break;
    case StyleVar_GroupBorderWidth: b.value=s.GroupBorderWidth; s.GroupBorderWidth=v; break;
    case StyleVar_HighlightConnectedLinks: b.value=s.HighlightConnectedLinks; s.HighlightConnectedLinks=v; break;
    case StyleVar_SnapLinkToPinDir: b.value=s.SnapLinkToPinDir; s.SnapLinkToPinDir=v; break;
    case StyleVar_HoveredNodeBorderOffset: b.value=s.HoverNodeBorderOffset; s.HoverNodeBorderOffset=v; break;
    case StyleVar_SelectedNodeBorderOffset: b.value=s.SelectedNodeBorderOffset; s.SelectedNodeBorderOffset=v; break;
    default: return;
    }
    impl.varStack.push_back(b);
}
void PushStyleVar(StyleVar i, float v) { pushVarFloat(i,v); }
void PushStyleVar(StyleVar i, const ImVec2& v) {
    if (!g_Current) return;
    auto& impl=*g_Current->m_Impl; auto& s=impl.style; Detail::EditorContext::Impl::VarBackup b{}; b.index=i; b.kind=2;
    switch(i) {
    case StyleVar_SourceDirection: b.value4=ImVec4(s.SourceDirection.x,s.SourceDirection.y,0,0); s.SourceDirection=v; break;
    case StyleVar_TargetDirection: b.value4=ImVec4(s.TargetDirection.x,s.TargetDirection.y,0,0); s.TargetDirection=v; break;
    case StyleVar_PivotAlignment: b.value4=ImVec4(s.PivotAlignment.x,s.PivotAlignment.y,0,0); s.PivotAlignment=v; break;
    case StyleVar_PivotSize: b.value4=ImVec4(s.PivotSize.x,s.PivotSize.y,0,0); s.PivotSize=v; break;
    case StyleVar_PivotScale: b.value4=ImVec4(s.PivotScale.x,s.PivotScale.y,0,0); s.PivotScale=v; break;
    default: return;
    }
    impl.varStack.push_back(b);
}
void PushStyleVar(StyleVar i, const ImVec4& v) {
    if (!g_Current || i != StyleVar_NodePadding) return;
    auto& impl=*g_Current->m_Impl;
    Detail::EditorContext::Impl::VarBackup b{}; b.index=i; b.kind=4; b.value4=impl.style.NodePadding; impl.style.NodePadding=v; impl.varStack.push_back(b);
}
void PopStyleVar(int count) {
    if (!g_Current) return;
    auto& impl=*g_Current->m_Impl; auto& s=impl.style;
    while (count-- > 0 && !impl.varStack.empty()) {
        auto b=impl.varStack.back(); impl.varStack.pop_back();
        if (b.kind==4 && b.index==StyleVar_NodePadding) s.NodePadding=b.value4;
        else if (b.kind==2) {
            ImVec2 v{b.value4.x,b.value4.y};
            switch(b.index){case StyleVar_SourceDirection:s.SourceDirection=v;break;case StyleVar_TargetDirection:s.TargetDirection=v;break;case StyleVar_PivotAlignment:s.PivotAlignment=v;break;case StyleVar_PivotSize:s.PivotSize=v;break;case StyleVar_PivotScale:s.PivotScale=v;break;default:break;}
        } else if (b.kind==1) {
            switch(b.index){case StyleVar_NodeRounding:s.NodeRounding=b.value;break;case StyleVar_NodeBorderWidth:s.NodeBorderWidth=b.value;break;case StyleVar_HoveredNodeBorderWidth:s.HoveredNodeBorderWidth=b.value;break;case StyleVar_SelectedNodeBorderWidth:s.SelectedNodeBorderWidth=b.value;break;case StyleVar_PinRounding:s.PinRounding=b.value;break;case StyleVar_PinBorderWidth:s.PinBorderWidth=b.value;break;case StyleVar_LinkStrength:s.LinkStrength=b.value;break;case StyleVar_ScrollDuration:s.ScrollDuration=b.value;break;case StyleVar_FlowMarkerDistance:s.FlowMarkerDistance=b.value;break;case StyleVar_FlowSpeed:s.FlowSpeed=b.value;break;case StyleVar_FlowDuration:s.FlowDuration=b.value;break;case StyleVar_PinCorners:s.PinCorners=b.value;break;case StyleVar_PinRadius:s.PinRadius=b.value;break;case StyleVar_PinArrowSize:s.PinArrowSize=b.value;break;case StyleVar_PinArrowWidth:s.PinArrowWidth=b.value;break;case StyleVar_GroupRounding:s.GroupRounding=b.value;break;case StyleVar_GroupBorderWidth:s.GroupBorderWidth=b.value;break;case StyleVar_HighlightConnectedLinks:s.HighlightConnectedLinks=b.value;break;case StyleVar_SnapLinkToPinDir:s.SnapLinkToPinDir=b.value;break;case StyleVar_HoveredNodeBorderOffset:s.HoverNodeBorderOffset=b.value;break;case StyleVar_SelectedNodeBorderOffset:s.SelectedNodeBorderOffset=b.value;break;default:break;}
        }
    }
}

void Begin(const char* id, const ImVec2& size) {
    if (!g_Current) return;
    auto& impl=*g_Current->m_Impl;
    if (impl.actionReleasePending) {
        impl.currentAction=nullptr;
        impl.sizeAction.m_SizedNode=nullptr;
        impl.dragAction.m_Objects.clear();
        impl.actionReleasePending=false;
    }
    const ImVec2 requested = (size.x>0 || size.y>0) ? size : ImGui::GetContentRegionAvail();
    ImGui::BeginChild(id, requested, false, ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse|ImGuiWindowFlags_NoMove);
    // The editor child has NoScrollbar/NoScrollWithMouse: its scroll is not
    // a second camera. Forcing SetScrollX/Y every frame introduces a deferred
    // Dear ImGui scroll update on top of the editor's own cursor-anchored pan,
    // making the canvas and pin positions oscillate under zoom.
    impl.active=true; impl.suspended=false; impl.canvasOriginScreen=ImGui::GetCursorScreenPos(); impl.canvasSize=ImGui::GetContentRegionAvail();
    g_Current->m_ViewScreen = ImRect(impl.canvasOriginScreen, ImVec2(impl.canvasOriginScreen.x+impl.canvasSize.x, impl.canvasOriginScreen.y+impl.canvasSize.y));

    // Smooth zoom is resolved before node submission so the complete frame uses
    // one coherent transform. The canvas point under the cursor remains fixed
    // throughout the interpolation instead of jumping one wheel notch at a time.
    ImGuiIO& beginIo = ImGui::GetIO();
    const bool beginCanvasHovered = g_Current->m_ViewScreen.Contains(beginIo.MousePos);
    // The custom canvas covers an ImGui child, but its content is rendered
    // through draw lists rather than ordinary selectable ImGui widgets. A
    // background click must explicitly give this child keyboard focus so the
    // editor-only Delete shortcut works without making it global.
    // Canvas-space hit testing is not ImGui window ownership. Popup menus
    // float over the canvas: a left-click on their TreeNode/Checkbox/Button
    // is geometrically inside m_ViewScreen, but must NOT focus this canvas.
    // SetWindowFocus() would close the popup before its items see the click.
    // Check the actual hovered ImGui child AND popup stack at the earliest
    // point, before NodeView's later ProcessInteractions() input guard.
    const bool canvasAcceptsMouseInput = beginCanvasHovered
        && ImGui::IsWindowHovered()
        && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId);
    if (canvasAcceptsMouseInput && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        ImGui::SetWindowFocus();
    if (impl.zoomTarget <= 0.0f) impl.zoomTarget = impl.zoom;
    if (canvasAcceptsMouseInput && std::abs(beginIo.MouseWheel) > 1e-6f) {
        // A wheel burst is one gesture: do not repeatedly sample the anchor
        // while the previous notch is animating, even if the pointer drifts.
        if (!impl.zoomAnimating) {
            impl.zoomAnchorScreen = beginIo.MousePos;
            impl.zoomAnchorCanvas = impl.toCanvasPrecise(beginIo.MousePos);
        }
        impl.zoomTarget = std::clamp(impl.zoomTarget * std::pow(1.16f, beginIo.MouseWheel), MIN_CANVAS_ZOOM, MAX_CANVAS_ZOOM);
        impl.zoomAnimating = true;
        if (!impl.config.EnableSmoothZoom) {
            impl.zoom = impl.zoomTarget;
            impl.zoomAnimating = false;
            // Without interpolation the animation block below does not execute.
            // Apply zoom and cursor-anchored translation in the same frame.
            impl.pan.x = static_cast<double>(impl.zoomAnchorScreen.x - impl.canvasOriginScreen.x)
                         - impl.zoomAnchorCanvas.x * impl.zoom;
            impl.pan.y = static_cast<double>(impl.zoomAnchorScreen.y - impl.canvasOriginScreen.y)
                         - impl.zoomAnchorCanvas.y * impl.zoom;
        }
    }
    if (impl.zoomAnimating) {
        // Monotone smoothing cannot overshoot a reversed wheel target. A
        // spring retaining its previous velocity caused visible wobble when
        // the user reversed zoom direction at high magnification.
        const float dt = std::clamp(std::max(0.0f, beginIo.DeltaTime), 0.0f, 1.0f / 20.0f);
        const float omega = std::max(7.5f, 12.5f * impl.config.SmoothZoomPower);
        const float alpha = -std::expm1(-omega * dt);
        impl.zoom += (impl.zoomTarget - impl.zoom) * alpha;
        if (std::abs(impl.zoomTarget - impl.zoom)
            <= std::max(1e-5f, 1e-4f * impl.zoomTarget)) {
            impl.zoom = impl.zoomTarget;
            impl.zoomAnimating = false;
        }
        impl.pan.x = static_cast<double>(impl.zoomAnchorScreen.x - impl.canvasOriginScreen.x)
                     - impl.zoomAnchorCanvas.x * impl.zoom;
        impl.pan.y = static_cast<double>(impl.zoomAnchorScreen.y - impl.canvasOriginScreen.y)
                     - impl.zoomAnchorCanvas.y * impl.zoom;
    }
    g_Current->m_ViewCanvas = ImRect(impl.toCanvas(g_Current->m_ViewScreen.Min), impl.toCanvas(g_Current->m_ViewScreen.Max));
    g_Current->m_Events.clear();
    // Resolve hover from the previous frame before invalidating its geometry.
    // This makes node/pin tooltips available while the current frame is being built.
    impl.refreshHoverTargets(true);
    impl.submitCounter = 0;
    impl.doubleNode={}; impl.doublePin={}; impl.doubleLink={};
    impl.backgroundClicked=false; impl.backgroundDoubleClicked=false;
    impl.interactionsProcessed=false;
    impl.linkDragReleased=false;
    impl.interactionBlockedThisFrame=false;
    for (auto& [_,n]:impl.nodes) { n->m_IsLive=false; n->m_HasRequestedSize=false; }
    for (auto& [_,p]:impl.pins) p->m_IsLive=false;
    for (auto& [_,l]:impl.links) l->m_IsLive=false;
    impl.drawList=ImGui::GetWindowDrawList(); impl.drawList->ChannelsSplit(4); impl.channelsSplit=true; impl.drawList->ChannelsSetCurrent(2);
    impl.drawList->ChannelsSetCurrent(0);
    impl.drawList->AddRectFilled(g_Current->m_ViewScreen.Min,g_Current->m_ViewScreen.Max,colorU32(impl.style.Colors[StyleColor_Bg]));
    const float grid=std::max(8.0f, 64.0f * impl.zoom);
    const ImU32 gridColor=colorU32(impl.style.Colors[StyleColor_Grid]);
    const float ox=static_cast<float>(std::fmod(impl.pan.x,grid)),
                oy=static_cast<float>(std::fmod(impl.pan.y,grid));
    for(float x=g_Current->m_ViewScreen.Min.x+ox;x<g_Current->m_ViewScreen.Max.x;x+=grid) impl.drawList->AddLine({x,g_Current->m_ViewScreen.Min.y},{x,g_Current->m_ViewScreen.Max.y},gridColor);
    for(float y=g_Current->m_ViewScreen.Min.y+oy;y<g_Current->m_ViewScreen.Max.y;y+=grid) impl.drawList->AddLine({g_Current->m_ViewScreen.Min.x,y},{g_Current->m_ViewScreen.Max.x,y},gridColor);
    impl.drawList->ChannelsSetCurrent(2);
}

void BeginNode(NodeId id) {
    if (!g_Current || !g_Current->m_Impl->active) return;
    auto& impl=*g_Current->m_Impl;
    Detail::Node* n=impl.ensureNode(id); n->m_IsLive=true; n->m_SubmitOrder=++impl.submitCounter; impl.currentNode=n; impl.groupSizeRequested=false; impl.explicitGroupSize={0,0};
    n->m_InlineVisualSubmitted = false;
    g_Current->m_NodeBuilder = {};

    // Node visuals must be composited as one z-ordered unit. The old global
    // channel split rendered every node background first, then every label, then
    // every pin, so text/pins from a lower node could remain visible through a
    // higher node even though the higher rectangle itself was correctly on top.
    //
    // FrameNode resolves ordinary node position/size before BeginNode(). That
    // rectangle is the *single* visual geometry for the frame: draw body and
    // outline now, immediately before this node's content, so the whole node
    // participates in one painter-order stream. EndNode only measures content;
    // it must not create a second, larger rectangle behind this one.
    if (impl.channelsSplit) impl.drawList->ChannelsSetCurrent(3);
    if (impl.drawList && n->m_HasRequestedSize && !n->m_Invisible) {
        // Groups must share the normal node painter-order channel. Rendering
        // their body in channel 1 at EndNode always put SOFA panels behind
        // every ordinary channel-3 node, regardless of the actual Z.
        const ImVec2 a=impl.toScreen(n->m_Rect.Min);
        const ImVec2 b=impl.toScreen(n->m_Rect.Max);
        const ImVec4 bg=impl.style.Colors[
            n->m_IsGroup ? StyleColor_GroupBg : StyleColor_NodeBg];
        const ImVec4 border=n->m_Selected ? impl.style.Colors[StyleColor_SelNodeBorder]
                                         : impl.style.Colors[StyleColor_NodeBorder];
        const float borderWidth=n->m_Selected ? impl.style.SelectedNodeBorderWidth
                                              : impl.style.NodeBorderWidth;
        const float rounding=(n->m_IsGroup ? impl.style.GroupRounding : impl.style.NodeRounding)*impl.zoom;
        impl.drawList->AddRectFilled(a,b,colorU32(bg),rounding);
        addRectCompat(impl.drawList,a,b,colorU32(border),rounding,
                      ImDrawFlags_RoundCornersAll,borderWidth*impl.zoom);
        n->m_InlineVisualSubmitted = true;
    }

    ImGui::PushID(reinterpret_cast<void*>(id.Get()));
    const ImVec2 screen=impl.toScreen(n->m_Position); const auto& p=impl.style.NodePadding;
    // The complete node-local coordinate system, including padding, lives in
    // logical canvas units.  The previous implementation left the padding in
    // raw screen pixels while scaling text/pin vertices, so content drifted
    // inward/outward relative to the node rectangle as zoom moved away from 1.
    impl.nodeContentStartScreen={screen.x+p.x*impl.zoom,screen.y+p.y*impl.zoom};
    // ImGui lays out labels/pins at integral pixels; only the final vertices
    // are translated and scaled to the precise projected node origin.
    ImGui::SetCursorScreenPos(impl.nodeLayoutOrigin()); impl.nodeContentStartCursor=ImGui::GetCursorPos();
    impl.nodeVertexStart = impl.drawList ? impl.drawList->VtxBuffer.Size : -1;
    impl.nodeLogicalClipActive = false;
    impl.nodeClipCommandStart = -1;
    // ImGui decides whether text is visible before EndNode transforms its
    // vertices. Inverse-transform the canvas clip for logical item submission
    // so a magnified label crossing the viewport edge is not culled early.
    if (impl.drawList && std::abs(impl.zoom-1.0f)>1e-4f) {
        const ImVec2 clipMin = impl.drawList->GetClipRectMin();
        const ImVec2 clipMax = impl.drawList->GetClipRectMax();
        impl.nodePhysicalClip = ImVec4(clipMin.x, clipMin.y, clipMax.x, clipMax.y);
        const ImVec2 projected = impl.nodeContentStartScreen;
        const ImVec2 layout = impl.nodeLayoutOrigin();
        const auto inverse = [&](ImVec2 a) {
            return ImVec2(layout.x+(a.x-projected.x)/impl.zoom,
                          layout.y+(a.y-projected.y)/impl.zoom);
        };
        ImGui::PushClipRect(inverse(clipMin), inverse(clipMax), false);
        impl.nodeClipCommandStart = impl.drawList->CmdBuffer.Size - 1;
        impl.nodeLogicalClipActive = true;
    }
    // Dear ImGui items are laid out in logical 1x node-local units and their
    // draw vertices are scaled at EndNode(). Remap the mouse through the inverse
    // node-local zoom while the node is being submitted so buttons, labels and
    // other embedded ImGui items keep correct hover/click behavior at any zoom.
    impl.mouseRemappedForNode = false;
    if (std::abs(impl.zoom-1.0f)>1e-4f) {
        ImGuiIO& io=ImGui::GetIO();
        impl.savedMousePos=io.MousePos;
        const ImVec2 layout = impl.nodeLayoutOrigin();
        io.MousePos={layout.x+(io.MousePos.x-impl.nodeContentStartScreen.x)/impl.zoom,
                     layout.y+(io.MousePos.y-impl.nodeContentStartScreen.y)/impl.zoom};
        impl.mouseRemappedForNode=true;
    }
    ImGui::BeginGroup();
}

void BeginPin(PinId id, PinKind kind) {
    if (!g_Current || !g_Current->m_Impl->currentNode) return;
    auto& impl=*g_Current->m_Impl;
    auto* p=impl.ensurePin(id); p->m_IsLive=true; p->m_Node=impl.currentNode; p->m_Kind=kind;
    p->m_HasExplicitRect=false; p->m_HasExplicitPivot=false; p->m_Rect={}; p->m_Pivot={}; p->m_HitRect={};
    impl.currentPin=p; impl.pinBeginScreen=ImGui::GetCursorScreenPos();
    if (impl.channelsSplit) impl.drawList->ChannelsSetCurrent(3);
    ImGui::PushID(reinterpret_cast<void*>(id.Get())); ImGui::BeginGroup();
}
void PinRect(const ImVec2& a,const ImVec2& b){ if(g_Current&&g_Current->m_Impl->currentPin){ auto* p=g_Current->m_Impl->currentPin; p->m_Rect=ImRect(g_Current->m_Impl->toCanvas(a),g_Current->m_Impl->toCanvas(b)); p->m_HasExplicitRect=true; } }
void PinPivotRect(const ImVec2& a,const ImVec2& b){ if(g_Current&&g_Current->m_Impl->currentPin){ auto* p=g_Current->m_Impl->currentPin; p->m_Pivot=ImRect(g_Current->m_Impl->toCanvas(a),g_Current->m_Impl->toCanvas(b)); p->m_HasExplicitPivot=true; } }
void PinPivotSize(const ImVec2&) {}
void PinPivotScale(const ImVec2&) {}
void PinPivotAlignment(const ImVec2&) {}
void EndPin() {
    if (!g_Current || !g_Current->m_Impl->currentPin) return;
    auto& impl=*g_Current->m_Impl;
    auto* p=impl.currentPin;
    ImGui::EndGroup();
    ImRect screen(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
    if (screen.GetWidth()<=0 || screen.GetHeight()<=0) screen=ImRect(impl.pinBeginScreen,ImGui::GetCursorScreenPos());

    // ImGui lays out node contents in logical (unzoomed) units. Convert the
    // item's local offset back to canvas space explicitly; the draw vertices are
    // scaled once at EndNode(). This keeps pin geometry exact at every zoom.
    if (!p->m_HasExplicitRect)
        p->m_Rect=ImRect(impl.localScreenToCanvas(screen.Min),impl.localScreenToCanvas(screen.Max));
    if (!p->m_HasExplicitPivot)
        p->m_Pivot=p->m_Rect;

    // A pin's label/row may be wide, but only its icon/pivot should steal mouse
    // events from the node. Clamp the interactive box around the pivot center.
    const ImVec2 c = p->m_Pivot.GetCenter();
    const float hit = 12.0f;
    p->m_HitRect = ImRect(ImVec2(c.x-hit,c.y-hit), ImVec2(c.x+hit,c.y+hit));

    ImGui::PopID(); impl.currentPin=nullptr; if(impl.channelsSplit) impl.drawList->ChannelsSetCurrent(3);
}
void Group(const ImVec2& size){ if(g_Current){g_Current->m_Impl->explicitGroupSize=size;g_Current->m_Impl->groupSizeRequested=true; if(g_Current->m_Impl->currentNode) g_Current->m_Impl->currentNode->m_IsGroup=true;} }

void EndNode() {
    if (!g_Current || !g_Current->m_Impl->currentNode) return;
    auto& impl=*g_Current->m_Impl; auto* n=impl.currentNode;
    // Commit any absolute cursor placement performed by the node renderer.
    // This is deliberately zero-sized: it only clears Dear ImGui's pending
    // SetCursorPos boundary state and cannot grow the logical node.
    ImGui::Dummy(ImVec2(0, 0));
    ImGui::EndGroup();
    if (impl.mouseRemappedForNode) {
        ImGui::GetIO().MousePos=impl.savedMousePos;
        impl.mouseRemappedForNode=false;
    }
    ImRect contentScreen(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
    const auto& p=impl.style.NodePadding;
    ImVec2 contentSize{std::max(1.0f,contentScreen.GetWidth()),std::max(1.0f,contentScreen.GetHeight())};
    // Keep the intrinsic ImGui content measurement separate from Group().  A
    // requested group rectangle is only a minimum; it must not mask text, pins or
    // widgets that actually need more room. Conversely, excluding Group() from
    // `contentMeasured` avoids the old requested-size -> measured-size feedback.
    const ImVec2 contentMeasured{contentSize.x+p.x+p.z,contentSize.y+p.y+p.w};
    ImVec2 measured=contentMeasured;
    if(impl.groupSizeRequested){measured.x=std::max(measured.x,impl.explicitGroupSize.x);measured.y=std::max(measured.y,impl.explicitGroupSize.y);}

    n->m_IsGroup = n->m_IsGroup || g_Current->m_NodeBuilder.m_IsGroup;
    if (n->m_InlineVisualSubmitted) {
        // Do not let ImGui's group measurement create a second geometry. The
        // resolved FrameNode size used at BeginNode is authoritative for
        // rendering, hit-testing, selection and overlap ordering.
        n->m_Size = n->m_RequestedSize;
    } else if (n->m_HasRequestedSize) {
        n->m_Size = {std::max(n->m_RequestedSize.x, contentMeasured.x),
                     std::max(n->m_RequestedSize.y, contentMeasured.y)};
    } else {
        n->m_Size = measured;
    }
    n->m_Size.x = std::max(1.0f,n->m_Size.x);
    n->m_Size.y = std::max(1.0f,n->m_Size.y);
    n->m_Rect=ImRect(n->m_Position,ImVec2(n->m_Position.x+n->m_Size.x,n->m_Position.y+n->m_Size.y));

    // Scale the node's submitted ImGui vertices around the logical content
    // origin. This gives the canvas a real visual zoom without changing the
    // persistent model geometry or accumulating measurement error.
    if (impl.drawList && impl.nodeVertexStart >= 0) {
        const ImVec2 projected = impl.nodeContentStartScreen;
        const ImVec2 layout = impl.nodeLayoutOrigin();
        for (int i=impl.nodeVertexStart;i<impl.drawList->VtxBuffer.Size;++i) {
            ImDrawVert& v=impl.drawList->VtxBuffer[i];
            v.pos.x = projected.x + (v.pos.x-layout.x)*impl.zoom;
            v.pos.y = projected.y + (v.pos.y-layout.y)*impl.zoom;
        }
    }
    if (impl.nodeLogicalClipActive) {
        // Restore the physical scissor for commands emitted while the
        // node's clip was inverse-scaled. Always crop to the canvas so menus
        // and adjacent panes cannot receive node drawing or mouse overlays.
        const ImVec2 projected = impl.nodeContentStartScreen;
        const ImVec2 layout = impl.nodeLayoutOrigin();
        const auto sx = [&](float x) { return projected.x+(x-layout.x)*impl.zoom; };
        const auto sy = [&](float y) { return projected.y+(y-layout.y)*impl.zoom; };
        for (int i=impl.nodeClipCommandStart; i<impl.drawList->CmdBuffer.Size; ++i) {
            ImDrawCmd& cmd=impl.drawList->CmdBuffer[i];
            if (cmd.ElemCount==0) continue;
            const ImVec4 logical=cmd.ClipRect;
            cmd.ClipRect=ImVec4(
                std::max(impl.nodePhysicalClip.x,sx(logical.x)),
                std::max(impl.nodePhysicalClip.y,sy(logical.y)),
                std::min(impl.nodePhysicalClip.z,sx(logical.z)),
                std::min(impl.nodePhysicalClip.w,sy(logical.w)));
        }
        ImGui::PopClipRect();
        impl.nodeLogicalClipActive=false;
        impl.nodeClipCommandStart=-1;
    }

    const ImVec2 a=impl.toScreen(n->m_Rect.Min), b=impl.toScreen(n->m_Rect.Max);
    if (!n->m_Invisible && !n->m_InlineVisualSubmitted) {
        // Groups, tree helpers and legacy nodes that did not have a resolved
        // rectangle before BeginNode still use the measurement-driven path.
        // Legacy nodes without resolved size still require a fallback. This
        // cannot be moved before their content without a precomputed size.
        if(impl.channelsSplit) impl.drawList->ChannelsSetCurrent(1);
        ImVec4 bg=n->m_IsGroup?impl.style.Colors[StyleColor_GroupBg]:impl.style.Colors[StyleColor_NodeBg];
        // Node hover is intentionally visual-neutral. Hover remains available
        // for tooltips/interactions, but only selected nodes get an accent.
        ImVec4 border=n->m_Selected ? impl.style.Colors[StyleColor_SelNodeBorder]
                                   : impl.style.Colors[StyleColor_NodeBorder];
        const float borderWidth = n->m_Selected ? impl.style.SelectedNodeBorderWidth
                                                : impl.style.NodeBorderWidth;
        impl.drawList->AddRectFilled(a,b,colorU32(bg),(n->m_IsGroup?impl.style.GroupRounding:impl.style.NodeRounding)*impl.zoom);
        addRectCompat(impl.drawList, a, b, colorU32(border),
                      (n->m_IsGroup ? impl.style.GroupRounding : impl.style.NodeRounding)*impl.zoom,
                      ImDrawFlags_RoundCornersAll, borderWidth*impl.zoom);
        if(impl.channelsSplit) impl.drawList->ChannelsSetCurrent(2);
    }
    ImGui::PopID(); impl.currentNode=nullptr; impl.nodeVertexStart=-1;
}
bool BeginGroupHint(NodeId){return false;} ImVec2 GetGroupMin(){return{};} ImVec2 GetGroupMax(){return{};} ImDrawList* GetHintForegroundDrawList(){return ImGui::GetWindowDrawList();} ImDrawList* GetHintBackgroundDrawList(){return ImGui::GetWindowDrawList();} void EndGroupHint(){}
ImDrawList* GetNodeBackgroundDrawList(NodeId){return ImGui::GetWindowDrawList();}

bool Link(LinkId id, PinId startId, PinId endId, const ImVec4& color, float thickness) {
    if(!g_Current) return false;
    auto& impl=*g_Current->m_Impl;
    auto* a=impl.ensurePin(startId);
    auto* b=impl.ensurePin(endId);
    if(!a||!b||!a->m_IsLive||!b->m_IsLive) return false;
    auto* l=impl.ensureLink(id); l->m_IsLive=true;l->m_StartPin=a;l->m_EndPin=b;l->m_Color=color;l->m_Thickness=thickness;
    ImVec2 p0=impl.toScreen(a->m_Pivot.GetCenter());
    ImVec2 p3=impl.toScreen(b->m_Pivot.GetCenter());
    p0.y += LINK_ANCHOR_Y_OFFSET * impl.zoom;
    p3.y += LINK_ANCHOR_Y_OFFSET * impl.zoom;
    ImRect startBounds{}, endBounds{};
    const ImRect* startPtr=nullptr; const ImRect* endPtr=nullptr;
    if(a->m_Node){startBounds=ImRect(impl.toScreen(a->m_Node->m_Rect.Min),impl.toScreen(a->m_Node->m_Rect.Max));startPtr=&startBounds;}
    if(b->m_Node){endBounds=ImRect(impl.toScreen(b->m_Node->m_Rect.Min),impl.toScreen(b->m_Node->m_Rect.Max));endPtr=&endBounds;}
    const LinkPath path=makeLinkPath(p0,a->m_Kind,p3,b->m_Kind,impl.zoom,startPtr,endPtr);
    constexpr float kOrderProbeDistanceCanvas = 240.0f;
    l->m_StartOrderProbe = impl.toCanvas(linkDepartureProbe(path, true,  kOrderProbeDistanceCanvas * impl.zoom));
    l->m_EndOrderProbe   = impl.toCanvas(linkDepartureProbe(path, false, kOrderProbeDistanceCanvas * impl.zoom));
    l->m_HasOrderProbes = true;
    if(impl.channelsSplit) impl.drawList->ChannelsSetCurrent(0);
    drawLinkPath(impl.drawList,path,colorU32(color),thickness*impl.zoom);

    const ImVec2 m=ImGui::GetMousePos();
    const float d=distanceToLinkPath(m,path);
    const bool hovered=d<=std::max(6.0f,thickness*impl.zoom+4.0f);
    if(hovered) impl.hoveredLink=id;

    // Selection/hover feedback is deliberately an overlay so the persistent
    // link color stays neutral (white/grey for normal links, black for proxies).
    if(l->m_Selected || hovered) {
        const ImVec4 accent=l->m_Selected ? impl.style.Colors[StyleColor_SelLinkBorder]
                                          : impl.style.Colors[StyleColor_HovLinkBorder];
        const float accentWidth=(thickness+(l->m_Selected?3.0f:1.5f))*impl.zoom;
        drawLinkPath(impl.drawList,path,colorU32(accent),accentWidth);
    }
    if(impl.channelsSplit) impl.drawList->ChannelsSetCurrent(2);
    return true;
}
void Flow(LinkId, FlowDirection) {}

static void drawCreatePreview(const ImVec4& color, float thickness) {
    if(!g_Current) return;
    auto& impl=*g_Current->m_Impl;
    if (!impl.linkDragMoved && !impl.linkDragReleased) return;
    const PinId startId = impl.linkDragStart ? impl.linkDragStart : impl.pendingNewStart;
    if(!startId || !impl.drawList) return;
    auto* start=g_Current->FindPin(startId);
    if(!start || !start->m_IsLive) return;
    ImVec2 p0=impl.toScreen(start->m_Pivot.GetCenter());
    p0.y += LINK_ANCHOR_Y_OFFSET * impl.zoom;
    ImVec2 p3=ImGui::GetMousePos();
    PinId targetId = impl.linkDragCandidate;
    if ((!targetId || targetId==startId) && impl.pendingNewEnd) targetId=impl.pendingNewEnd;
    if ((!targetId || targetId==startId) && impl.hoveredPin) targetId=impl.hoveredPin;
    if(targetId && targetId!=startId)
        if(auto* target=g_Current->FindPin(targetId)) {
            p3=impl.toScreen(target->m_Pivot.GetCenter());
            p3.y += LINK_ANCHOR_Y_OFFSET * impl.zoom;
        }
    PinKind endKind = start->m_Kind == PinKind::Output ? PinKind::Input : PinKind::Output;
    if(targetId && targetId!=startId)
        if(auto* target=g_Current->FindPin(targetId)) endKind=target->m_Kind;
    ImRect startBounds{}, endBounds{};
    const ImRect* startPtr=nullptr; const ImRect* endPtr=nullptr;
    if(start->m_Node){startBounds=ImRect(impl.toScreen(start->m_Node->m_Rect.Min),impl.toScreen(start->m_Node->m_Rect.Max));startPtr=&startBounds;}
    if(targetId && targetId!=startId) {
        if(auto* target=g_Current->FindPin(targetId); target && target->m_Node) {
            endBounds=ImRect(impl.toScreen(target->m_Node->m_Rect.Min),impl.toScreen(target->m_Node->m_Rect.Max));
            endPtr=&endBounds;
        }
    }
    const LinkPath path=makeLinkPath(p0,start->m_Kind,p3,endKind,impl.zoom,startPtr,endPtr);
    // Creation preview belongs above nodes but below pin glyphs (channel 3).
    // Keeping it in channel 2 guarantees pins remain visually on top.
    if(impl.channelsSplit) impl.drawList->ChannelsSetCurrent(2);
    drawLinkPath(impl.drawList,path,colorU32(color),std::max(1.0f,thickness)*impl.zoom);
}

static int resizeEdgeMask(const Detail::Node* node, const ImVec2& mouseCanvas, float edge) {
    if (!node || !node->m_IsGroup) return 0;
    const bool withinX = mouseCanvas.x >= node->m_Rect.Min.x-edge && mouseCanvas.x <= node->m_Rect.Max.x+edge;
    const bool withinY = mouseCanvas.y >= node->m_Rect.Min.y-edge && mouseCanvas.y <= node->m_Rect.Max.y+edge;
    if (!withinX || !withinY) return 0;
    int mask=0;
    if (std::abs(mouseCanvas.x-node->m_Rect.Min.x)<=edge) mask|=1;
    if (std::abs(mouseCanvas.y-node->m_Rect.Min.y)<=edge) mask|=2;
    if (std::abs(mouseCanvas.x-node->m_Rect.Max.x)<=edge) mask|=4;
    if (std::abs(mouseCanvas.y-node->m_Rect.Max.y)<=edge) mask|=8;
    return mask;
}

static void setResizeCursor(int mask) {
    const bool horizontal = (mask & (1|4)) != 0;
    const bool vertical   = (mask & (2|8)) != 0;
    if (horizontal && vertical) {
        const bool nwse = ((mask & 1) && (mask & 2)) || ((mask & 4) && (mask & 8));
        ImGui::SetMouseCursor(nwse ? ImGuiMouseCursor_ResizeNWSE : ImGuiMouseCursor_ResizeNESW);
    } else if (horizontal) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    } else if (vertical) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
    }
}

static void updateInteractions() {
    if(!g_Current) return;
    auto& impl=*g_Current->m_Impl;
    ImGuiIO& io=ImGui::GetIO();
    // A canvas-space rectangle can lie *under* an active ImGui popup.
    // Give the popup exclusive mouse ownership: context clicks, node drags,
    // panning and selection must not compete with its controls.
    const bool canvasHovered = g_Current->m_ViewScreen.Contains(io.MousePos)
        && ImGui::IsWindowHovered()
        && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId);

    impl.refreshHoverTargets(true);

    // Resolve a stable connection target independently from ordinary hover. The
    // compact hover hit-box is good for node interaction, but it is too strict
    // for a drag gesture and caused QueryNewLink() to oscillate frame-to-frame.
    if (impl.linkDragStart && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        const float dx = io.MousePos.x - impl.linkDragStartScreen.x;
        const float dy = io.MousePos.y - impl.linkDragStartScreen.y;
        if (!impl.linkDragMoved && std::hypot(dx,dy) > 3.0f)
            impl.linkDragMoved = true;
        PinId candidate{};
        if (impl.hoveredPin && impl.hoveredPin != impl.linkDragStart)
            candidate = impl.hoveredPin;
        if (!candidate)
            candidate = impl.findConnectionCandidate(impl.linkDragStart, io.MousePos, true);
        if (candidate)
            impl.linkDragCandidate = candidate;
        else if (!impl.keepStickyConnectionCandidate(impl.linkDragCandidate, io.MousePos, true))
            impl.linkDragCandidate = {};
    }

    // Same-frame hover feedback is deliberately pin-only. Node hover remains
    // available to tooltips but does not alter the node body/border.
    if (impl.drawList) {
        if (impl.channelsSplit) impl.drawList->ChannelsSetCurrent(3);
        if (impl.hoveredPin) {
            if (auto* pin=g_Current->FindPin(impl.hoveredPin); pin && pin->m_IsLive) {
                const ImRect r(pin->m_HitRect.GetWidth()>0.0f ? pin->m_HitRect : pin->m_Pivot);
                ImVec2 a=impl.toScreen(r.Min), b=impl.toScreen(r.Max);
                impl.drawList->AddRectFilled(a,b,IM_COL32(255,255,255,28),4.0f*impl.zoom);
            }
        }
        if (impl.channelsSplit) impl.drawList->ChannelsSetCurrent(2);
    }

    const ImVec2 mouseCanvas=impl.toCanvas(io.MousePos);

    // Rectangle selection lives entirely in the backend.  It starts only from
    // the empty canvas, never from pins/nodes/embedded controls, and selects
    // visible real nodes (resize helpers are marked invisible).
    if (impl.boxSelecting && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        impl.boxSelectionCurrentCanvas = mouseCanvas;
        const float dx = impl.boxSelectionCurrentCanvas.x - impl.boxSelectionStartCanvas.x;
        const float dy = impl.boxSelectionCurrentCanvas.y - impl.boxSelectionStartCanvas.y;
        if (std::hypot(dx, dy) > 3.0f) impl.boxSelectionMoved = true;

        if (impl.boxSelectionMoved) {
            const ImVec2 mn{std::min(impl.boxSelectionStartCanvas.x, impl.boxSelectionCurrentCanvas.x),
                            std::min(impl.boxSelectionStartCanvas.y, impl.boxSelectionCurrentCanvas.y)};
            const ImVec2 mx{std::max(impl.boxSelectionStartCanvas.x, impl.boxSelectionCurrentCanvas.x),
                            std::max(impl.boxSelectionStartCanvas.y, impl.boxSelectionCurrentCanvas.y)};
            const ImRect selectionRect(mn, mx);

            bool changed = false;
            for (auto& [nodeKey, node] : impl.nodes) {
                if (!node || !node->m_IsLive || node->m_Invisible) continue;
                const bool inside = selectionRect.Overlaps(node->m_Rect);
                const bool selected = inside || impl.boxSelectionBase.count(nodeKey) != 0;
                if (node->m_Selected != selected) {
                    node->m_Selected = selected;
                    changed = true;
                }
            }
            if (changed) impl.selectionChanged = true;

            if (impl.channelsSplit) impl.drawList->ChannelsSetCurrent(3);
            const ImVec2 a = impl.toScreen(mn);
            const ImVec2 b = impl.toScreen(mx);
            impl.drawList->AddRectFilled(a, b, colorU32(impl.style.Colors[StyleColor_NodeSelRect]));
            impl.drawList->AddRect(a, b, colorU32(impl.style.Colors[StyleColor_NodeSelRectBorder]),
                                   0.0f, 0, std::max(1.0f, impl.zoom));
            if (impl.channelsSplit) impl.drawList->ChannelsSetCurrent(2);
        }
    }

    if(canvasHovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        if(impl.hoveredPin) impl.doublePin=impl.hoveredPin; else if(impl.hoveredLink) impl.doubleLink=impl.hoveredLink; else if(impl.hoveredNode) impl.doubleNode=impl.hoveredNode; else impl.backgroundDoubleClicked=true;
    }
    // Right button: click opens a context menu, drag pans. Delay the context
    // decision until release so navigation never opens a popup underneath it.
    if(canvasHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        impl.rightButtonDown=true; impl.rightPanning=false; impl.rightPressScreen=io.MousePos;
        impl.rightPressPin=impl.hoveredPin; impl.rightPressNode=impl.hoveredNode;
        impl.rightPressLink=impl.hoveredLink; impl.rightPressBackground=!impl.hoveredPin&&!impl.hoveredNode&&!impl.hoveredLink;
    }
    if(impl.rightButtonDown && ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
        const float dragDistance=std::hypot(io.MousePos.x-impl.rightPressScreen.x,io.MousePos.y-impl.rightPressScreen.y);
        if(dragDistance>3.0f) impl.rightPanning=true;
        if(impl.rightPanning) {
            impl.zoomAnimating=false; impl.zoomTarget=impl.zoom;
            impl.pan.x+=io.MouseDelta.x; impl.pan.y+=io.MouseDelta.y;
        }
    }
    if(impl.rightButtonDown && ImGui::IsMouseReleased(ImGuiMouseButton_Right)) {
        if(!impl.rightPanning) {
            impl.contextPin=impl.rightPressPin; impl.contextNode=impl.rightPressNode; impl.contextLink=impl.rightPressLink;
            impl.contextBackground=impl.rightPressBackground;
        }
        impl.rightButtonDown=false; impl.rightPanning=false; impl.rightPressPin={}; impl.rightPressNode={}; impl.rightPressLink={}; impl.rightPressBackground=false;
    }

    // Show the appropriate resize cursor before starting the gesture. Resize
    // proxy nodes are groups placed just behind the visible node, so only their
    // exposed border captures this path.
    Detail::Node* hoveredResizeNode = nullptr;
    int hoverResizeEdges = 0;
    float bestResizeZ = -std::numeric_limits<float>::infinity();
    std::uint64_t bestResizeSubmit = 0;
    float bestResizeArea = std::numeric_limits<float>::infinity();
    // Keep resize acquisition comfortably large in screen pixels at every zoom.
    // The previous canvas-space constant became only a few physical pixels when
    // zoomed out, making the cursor/gesture needlessly fragile.
    const float resizeEdgeScreen=std::max(9.0f, impl.style.GroupBorderWidth+4.0f);
    const float resizeEdge=resizeEdgeScreen/std::max(impl.zoom, 1e-3f);
    // Scan resize/group nodes independently of ordinary node hover. A transparent
    // resize proxy deliberately sits behind the visible node, so normal Z-based
    // hover would otherwise hide its border exactly where resizing is expected.
    for (auto* candidate : impl.orderedNodes) {
        if (!candidate || !candidate->m_IsLive || !candidate->m_IsGroup) continue;
        const int edges=resizeEdgeMask(candidate,mouseCanvas,resizeEdge);
        const float area=std::max(0.0f,candidate->m_Rect.GetWidth())*std::max(0.0f,candidate->m_Rect.GetHeight());
        const float z = candidate->effectiveZ();
        if (edges && (z > bestResizeZ
                      || (std::abs(z-bestResizeZ)<=1e-5f && candidate->m_SubmitOrder > bestResizeSubmit)
                      || (std::abs(z-bestResizeZ)<=1e-5f && candidate->m_SubmitOrder == bestResizeSubmit && area < bestResizeArea))) {
            bestResizeZ=z; bestResizeSubmit=candidate->m_SubmitOrder; bestResizeArea=area;
            hoveredResizeNode=candidate; hoverResizeEdges=edges;
        }
    }
    const bool canStartResize = hoveredResizeNode && hoverResizeEdges
                                && !impl.hoveredPin && !impl.hoveredLink
                                && !impl.interactionBlockedThisFrame;
    if(impl.resizing) setResizeCursor(impl.resizeEdges);
    else if(canStartResize) setResizeCursor(hoverResizeEdges);

    if(canvasHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        // Cursor feedback and transaction ownership deliberately use the same
        // predicate.  If the user sees a resize cursor, the press starts resize
        // immediately; it cannot fall through to a node drag.  Pins/links still
        // have priority because canStartResize excludes them.
        if(canStartResize) {
            impl.resizing=true; impl.resizeEdges=hoverResizeEdges; impl.resizeNode=hoveredResizeNode;
            impl.sizeAction.m_SizedNode=hoveredResizeNode; impl.currentAction=&impl.sizeAction;
            g_Current->m_Events.push_back({Detail::RenderEvent::Type::NodePressed,hoveredResizeNode->m_ID,{},{},mouseCanvas});
        } else if(impl.interactionBlockedThisFrame) {
            // An ImGui control owns this click.
        } else if(impl.hoveredPin) {
            impl.linkDragStart=impl.hoveredPin;
            impl.linkDragCandidate={};
            impl.linkDragStartScreen=io.MousePos;
            impl.linkDragMoved=false;
            impl.pendingNewStart={}; impl.pendingNewEnd={};
            impl.newLinkPending=false; impl.linkDragReleased=false;
            g_Current->m_Events.push_back({Detail::RenderEvent::Type::PinPressed,{},impl.hoveredPin,{},mouseCanvas});
        } else if(impl.hoveredLink) {
            // Links intentionally beat both node bodies and transparent resize
            // proxies. Internal proxy wiring often lies exactly on/inside a
            // group edge and must remain selectable there.
            auto* l=g_Current->FindLink(impl.hoveredLink);
            if(l) {
                if(!io.KeyCtrl) ClearSelection();
                l->m_Selected=true;
                impl.selectionChanged=true;
                g_Current->m_Events.push_back({Detail::RenderEvent::Type::LinkPressed,{},{},l->m_ID,mouseCanvas});
            }
        } else if(impl.hoveredNode) {
            auto* n=g_Current->FindNode(impl.hoveredNode);
            if(n) {
                impl.bringToFront(n);
                // Ctrl follows conventional additive/toggle selection:
                //  - Ctrl-click an unselected node adds it;
                //  - Ctrl-click an already-selected node removes it on release;
                //  - Ctrl-drag keeps the node selected during the gesture so
                //    ASSIST grouping/ungrouping can still use the drag set.
                impl.ctrlToggleNode=nullptr;
                impl.plainClickCollapseNode=nullptr;
                if(io.KeyCtrl) {
                    if(n->m_Selected) impl.ctrlToggleNode=n;
                    else { n->m_Selected=true; impl.selectionChanged=true; }
                } else if (!n->m_Selected) {
                    // Clicking an unselected node selects only that node.
                    ClearSelection();
                    n->m_Selected=true;
                    impl.selectionChanged=true;
                } else {
                    // Preserve a multi-selection while the pointer is held so
                    // dragging any selected member moves the complete set.
                    // A click without a real drag still collapses to this node
                    // on release, preserving the editor's single-click rule.
                    std::size_t selectedNodes = 0;
                    for (const auto& [_, object] : impl.objects)
                        if (object && object->m_Node && object->m_Node->m_Selected)
                            ++selectedNodes;
                    if (selectedNodes > 1)
                        impl.plainClickCollapseNode = n;
                }
                impl.dragging=true;impl.lastMouseCanvas=mouseCanvas;impl.dragPressScreen=io.MousePos;impl.dragMoved=false;impl.dragAction.m_Objects.clear();
                for(auto& [_,obj]:impl.objects) if(obj->m_Node&&obj->m_Node->m_Selected) impl.dragAction.m_Objects.push_back(obj.get());
                impl.dragAction.m_IsActive=true;impl.currentAction=&impl.dragAction;
                g_Current->m_Events.push_back({Detail::RenderEvent::Type::NodePressed,n->m_ID,{},{},mouseCanvas});
            }
        } else {
            impl.boxSelectionBase.clear();
            if (io.KeyCtrl) {
                for (auto& [nodeKey, node] : impl.nodes)
                    if (node && node->m_IsLive && !node->m_Invisible && node->m_Selected)
                        impl.boxSelectionBase.insert(nodeKey);
            } else {
                ClearSelection();
            }
            impl.boxSelecting = true;
            impl.boxSelectionMoved = false;
            impl.boxSelectionStartCanvas = mouseCanvas;
            impl.boxSelectionCurrentCanvas = mouseCanvas;
            impl.backgroundClicked=true; impl.backgroundClickButton=ImGuiMouseButton_Left;
            g_Current->m_Events.push_back({Detail::RenderEvent::Type::BackgroundPressed,{},{},{},mouseCanvas});
        }
    }
    if(impl.dragging && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        const float pressDx=io.MousePos.x-impl.dragPressScreen.x;
        const float pressDy=io.MousePos.y-impl.dragPressScreen.y;
        if(!impl.dragMoved && std::hypot(pressDx,pressDy)>3.0f) impl.dragMoved=true;
        ImVec2 d{mouseCanvas.x-impl.lastMouseCanvas.x,mouseCanvas.y-impl.lastMouseCanvas.y}; impl.lastMouseCanvas=mouseCanvas;
        if(std::abs(d.x)>1e-6f || std::abs(d.y)>1e-6f){for(auto* obj:impl.dragAction.m_Objects)obj->UpdateDrag(d); if(!impl.dragAction.m_Objects.empty())g_Current->m_Events.push_back({Detail::RenderEvent::Type::NodeDragged,impl.dragAction.m_Objects.front()->m_Node->m_ID,{},{},mouseCanvas});}
    }
    if(impl.resizing && ImGui::IsMouseDown(ImGuiMouseButton_Left) && impl.resizeNode) {
        // Persistent resizing is owned by ASSIST's NodeActionGui. Keep the helper
        // node geometry stable and expose only the SizeAction transaction here.
        g_Current->m_Events.push_back({Detail::RenderEvent::Type::NodeResized,impl.resizeNode->m_ID,{},{},mouseCanvas});
    }
    if(canvasHovered && !impl.interactionBlockedThisFrame && ImGui::IsMouseDragging(ImGuiMouseButton_Middle,0.0f)) {
        impl.zoomAnimating=false; impl.zoomTarget=impl.zoom;
        impl.pan.x+=io.MouseDelta.x; impl.pan.y+=io.MouseDelta.y;
    }
    if(ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
        if(impl.linkDragStart) {
            impl.linkDragReleased=true;
            PinId releasedTarget = impl.linkDragCandidate;
            if (!releasedTarget && impl.hoveredPin && impl.hoveredPin!=impl.linkDragStart)
                releasedTarget = impl.hoveredPin;
            if(impl.linkDragMoved && releasedTarget && releasedTarget!=impl.linkDragStart){
                impl.pendingNewStart=impl.linkDragStart;
                impl.pendingNewEnd=releasedTarget;
                impl.newLinkPending=true;
            } else {
                impl.pendingNewStart={}; impl.pendingNewEnd={};
                impl.newLinkPending=false;
            }
            g_Current->m_Events.push_back({Detail::RenderEvent::Type::PinReleased,{},releasedTarget,{},mouseCanvas});
            impl.linkDragStart={};
            impl.linkDragCandidate={};
            impl.linkDragMoved=false;
        }
        if(impl.ctrlToggleNode && !impl.dragMoved) {
            impl.ctrlToggleNode->m_Selected=false;
            impl.selectionChanged=true;
        }
        impl.ctrlToggleNode=nullptr;
        Detail::Node* collapseAfterClick = impl.plainClickCollapseNode;
        impl.plainClickCollapseNode = nullptr;
        if (collapseAfterClick && !impl.dragMoved) {
            ClearSelection();
            collapseAfterClick->m_Selected = true;
            impl.selectionChanged = true;
        }
        impl.dragMoved=false;
        impl.dragging=false;impl.resizing=false;impl.resizeEdges=0;impl.resizeNode=nullptr;
        impl.boxSelecting=false;
        impl.boxSelectionMoved=false;
        impl.boxSelectionBase.clear();
        impl.dragAction.m_IsActive=false;
        if (impl.currentAction) impl.actionReleasePending=true;
    }
}

void BlockInteractionsForCurrentFrame() { if(g_Current) g_Current->m_Impl->interactionBlockedThisFrame=true; }

void ProcessInteractions() {
    if(!g_Current || !g_Current->m_Impl->active || g_Current->m_Impl->interactionsProcessed) return;
    updateInteractions();
    g_Current->m_Impl->interactionsProcessed=true;
}

void End() {
    if(!g_Current) return;
    auto& impl=*g_Current->m_Impl;
    if(!impl.interactionsProcessed) ProcessInteractions();
    if(impl.channelsSplit){impl.drawList->ChannelsMerge();impl.channelsSplit=false;}
    impl.active=false; ImGui::EndChild();
}
bool BeginCreate(const ImVec4& color,float thickness){
    if(!g_Current)return false;
    auto& i=*g_Current->m_Impl;
    i.createQueryActive=true; i.createPreviewColor=color; i.createPreviewThickness=thickness;
    const bool active=bool(i.linkDragStart)||i.newLinkPending||i.linkDragReleased;
    // With no candidate target, draw the neutral/free preview immediately. If a
    // target exists, AcceptNewItem/RejectNewItem will draw it in green/red.
    if(active && i.linkDragMoved && (!i.hoveredPin || i.hoveredPin==i.linkDragStart) && !i.pendingNewEnd)
        drawCreatePreview(color,thickness);
    return active;
}
bool QueryNewLink(PinId* a,PinId* b){
    if(!g_Current)return false;
    auto& i=*g_Current->m_Impl;
    PinId start{}, end{};
    if(i.newLinkPending){start=i.pendingNewStart;end=i.pendingNewEnd;}
    else if(i.linkDragStart && i.linkDragCandidate && i.linkDragCandidate!=i.linkDragStart){start=i.linkDragStart;end=i.linkDragCandidate;}
    else if(i.linkDragStart && i.hoveredPin && i.hoveredPin!=i.linkDragStart){start=i.linkDragStart;end=i.hoveredPin;}
    else return false;
    if (a) *a = start;
    if (b) *b = end;
    return true;
}
bool QueryNewLink(PinId*a,PinId*b,const ImVec4&,float){return QueryNewLink(a,b);} bool QueryNewNode(PinId*){return false;} bool QueryNewNode(PinId*,const ImVec4&,float){return false;}
bool AcceptNewItem(){if(!g_Current)return false;return g_Current->m_Impl->linkDragReleased;}
bool AcceptNewItem(const ImVec4& color,float thickness){
    if(!g_Current)return false;
    auto& i=*g_Current->m_Impl; i.createPreviewColor=color; i.createPreviewThickness=thickness;
    if(i.linkDragMoved || i.linkDragReleased) drawCreatePreview(color,thickness);
    return i.linkDragReleased;
}
void RejectNewItem(){if(g_Current&&g_Current->m_Impl->linkDragReleased)g_Current->m_Impl->newLinkPending=false;}
void RejectNewItem(const ImVec4& color,float thickness){
    if(!g_Current)return;
    auto& i=*g_Current->m_Impl; i.createPreviewColor=color; i.createPreviewThickness=thickness;
    if(i.linkDragMoved || i.linkDragReleased) drawCreatePreview(color,thickness);
    if(i.linkDragReleased)i.newLinkPending=false;
}
void EndCreate(){if(g_Current){auto&i=*g_Current->m_Impl;i.createQueryActive=false;if(i.linkDragReleased){i.linkDragReleased=false;i.newLinkPending=false;i.pendingNewStart={};i.pendingNewEnd={};i.linkDragCandidate={};}}}
bool BeginDelete(){
    if(!g_Current)return false;
    auto& i=*g_Current->m_Impl;
    i.deleteLinks.clear();i.deleteNodes.clear();i.deleteLinkCursor=i.deleteNodeCursor=0;
    // Delete is an editor shortcut, not a global shortcut.  A selected node may
    // remain selected while the user edits an InputText/Data widget; consuming
    // Delete in that situation used to remove the node instead of one character.
    // Require keyboard focus to belong to this editor child (or one of its own
    // children), and never steal Delete from an active/text-input ImGui item.
    const bool editorFocused=ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows);
    const bool editingText=ImGui::GetIO().WantTextInput;
    const bool activeWidget=ImGui::IsAnyItemActive();
    if(editorFocused && !editingText && !activeWidget && ImGui::IsKeyPressed(ImGuiKey_Delete)){
        for(auto&[_,l]:i.links)if(l->m_Selected)i.deleteLinks.push_back(l->m_ID);
        for(auto&[_,n]:i.nodes)if(n->m_Selected)i.deleteNodes.push_back(n->m_ID);
    }
    return !i.deleteLinks.empty()||!i.deleteNodes.empty();
}
bool QueryDeletedLink(LinkId* id,PinId* a,PinId* b){if(!g_Current)return false;auto&i=*g_Current->m_Impl;if(i.deleteLinkCursor>=i.deleteLinks.size())return false;i.queriedDeleteLink=i.deleteLinks[i.deleteLinkCursor++];if(id)*id=i.queriedDeleteLink;if(auto*l=g_Current->FindLink(i.queriedDeleteLink)){if(a&&l->m_StartPin)*a=l->m_StartPin->m_ID;if(b&&l->m_EndPin)*b=l->m_EndPin->m_ID;}return true;}
bool QueryDeletedNode(NodeId* id){if(!g_Current)return false;auto&i=*g_Current->m_Impl;if(i.deleteNodeCursor>=i.deleteNodes.size())return false;i.queriedDeleteNode=i.deleteNodes[i.deleteNodeCursor++];if(id)*id=i.queriedDeleteNode;return true;}
bool AcceptDeletedItem(bool){
    if(!g_Current)return false;
    auto&i=*g_Current->m_Impl;
    if(i.queriedDeleteLink){
        const LinkId id=i.queriedDeleteLink;
        i.queriedDeleteLink={};
        DeleteLink(id);
        return true;
    }
    if(i.queriedDeleteNode){
        const NodeId id=i.queriedDeleteNode;
        i.queriedDeleteNode={};
        DeleteNode(id);
        return true;
    }
    return false;
}
void RejectDeletedItem(){if(g_Current){g_Current->m_Impl->queriedDeleteLink={};g_Current->m_Impl->queriedDeleteNode={};}} void EndDelete(){}

void SetNodePosition(NodeId id,const ImVec2& p){
    if(!g_Current) return;
    auto& impl = *g_Current->m_Impl;
    auto* n = impl.ensureNode(id);
    n->m_Position = p;
    n->m_Rect = ImRect(p, ImVec2(p.x+n->m_Size.x, p.y+n->m_Size.y));
    // ASSIST historically calls SetNodePosition immediately after BeginNode.
    // Re-anchor the still-empty ImGui group so this source-compatible order
    // renders at the requested position in the same frame.
    if (impl.currentNode == n) {
        const auto& pad = impl.style.NodePadding;
        // Match BeginNode(): padding is expressed in canvas coordinates.
        // Otherwise a repositioned node's contents and pins drift away from
        // its body by (zoom - 1) * padding during smooth zoom.
        impl.nodeContentStartScreen = impl.toScreen(ImVec2(p.x, p.y));
        impl.nodeContentStartScreen.x += pad.x * impl.zoom;
        impl.nodeContentStartScreen.y += pad.y * impl.zoom;
        // Older callers may SetNodePosition immediately after BeginNode.
        // Retarget the logical clip before those nodes submit any items.
        if (impl.nodeLogicalClipActive) {
            ImGui::PopClipRect();
            const ImVec2 projected=impl.nodeContentStartScreen;
            const ImVec2 layout=impl.nodeLayoutOrigin();
            const ImVec4 clip=impl.nodePhysicalClip;
            ImGui::PushClipRect(
                ImVec2(layout.x+(clip.x-projected.x)/impl.zoom,
                       layout.y+(clip.y-projected.y)/impl.zoom),
                ImVec2(layout.x+(clip.z-projected.x)/impl.zoom,
                       layout.y+(clip.w-projected.y)/impl.zoom), false);
            impl.nodeClipCommandStart=impl.drawList->CmdBuffer.Size-1;
        }
        ImGui::SetCursorScreenPos(impl.nodeLayoutOrigin());
        impl.nodeContentStartCursor = ImGui::GetCursorPos();
    }
}
void SetNodeSize(NodeId id,const ImVec2&s){if(g_Current){auto*n=g_Current->m_Impl->ensureNode(id);n->m_RequestedSize={std::max(1.0f,s.x),std::max(1.0f,s.y)};n->m_HasRequestedSize=true;n->m_Size=n->m_RequestedSize;n->m_Rect=ImRect(n->m_Position,ImVec2(n->m_Position.x+n->m_Size.x,n->m_Position.y+n->m_Size.y));}}
void SetNodeInvisible(NodeId id,bool invisible){if(g_Current){auto*n=g_Current->m_Impl->ensureNode(id);n->m_Invisible=invisible;if(invisible)n->m_Selected=false;}}
void SetNodeIsGroup(NodeId id,bool group){if(g_Current && id){auto*n=g_Current->m_Impl->ensureNode(id);n->m_IsGroup=group;}}
void SetGroupSize(NodeId id,const ImVec2&s){if(g_Current){SetNodeSize(id,s);auto*n=g_Current->m_Impl->ensureNode(id);n->m_IsGroup=true;}}
ImVec2 GetNodePosition(NodeId id){if(auto*n=g_Current?g_Current->FindNode(id):nullptr)return n->m_Position;return{};} ImVec2 GetNodeSize(NodeId id){if(auto*n=g_Current?g_Current->FindNode(id):nullptr)return n->m_Size;return{};}
void CenterNodeOnScreen(NodeId id){if(!g_Current)return;if(auto*n=g_Current->FindNode(id)){auto&i=*g_Current->m_Impl;i.pan={i.canvasSize.x*0.5f-(n->m_Position.x+n->m_Size.x*0.5f),i.canvasSize.y*0.5f-(n->m_Position.y+n->m_Size.y*0.5f)};}}
void SetNodeZPosition(NodeId id,float z){if(auto*n=g_Current?g_Current->m_Impl->ensureNode(id):nullptr)n->m_Z=z;} float GetNodeZPosition(NodeId id){if(auto*n=g_Current?g_Current->FindNode(id):nullptr)return n->effectiveZ();return 0;} void RestoreNodeState(NodeId){}
void Suspend(){if(g_Current)g_Current->m_Impl->suspended=true;} void Resume(){if(g_Current)g_Current->m_Impl->suspended=false;} bool IsSuspended(){return g_Current&&g_Current->m_Impl->suspended;} bool IsActive(){return g_Current&&g_Current->m_Impl->active;}

bool HasSelectionChanged(){if(!g_Current)return false;bool r=g_Current->m_Impl->selectionChanged;g_Current->m_Impl->selectionChanged=false;return r;}
int GetSelectedObjectCount(){if(!g_Current)return 0;int n=0;for(auto&[_,v]:g_Current->m_Impl->nodes)if(v->m_Selected)++n;for(auto&[_,v]:g_Current->m_Impl->links)if(v->m_Selected)++n;return n;}
int GetSelectedNodes(NodeId*out,int size){if(!g_Current)return 0;int n=0;for(auto&[_,v]:g_Current->m_Impl->nodes)if(v->m_Selected){if(n<size)out[n]=v->m_ID;++n;}return std::min(n,size);}
int GetSelectedLinks(LinkId*out,int size){if(!g_Current)return 0;int n=0;for(auto&[_,v]:g_Current->m_Impl->links)if(v->m_Selected){if(n<size)out[n]=v->m_ID;++n;}return std::min(n,size);}
bool IsNodeSelected(NodeId id){auto*n=g_Current?g_Current->FindNode(id):nullptr;return n&&n->m_Selected;} bool IsLinkSelected(LinkId id){auto*l=g_Current?g_Current->FindLink(id):nullptr;return l&&l->m_Selected;}
void ClearSelection(){if(!g_Current)return;for(auto&[_,v]:g_Current->m_Impl->nodes)v->m_Selected=false;for(auto&[_,v]:g_Current->m_Impl->links)v->m_Selected=false;g_Current->m_Impl->selectionChanged=true;}
void SelectNode(NodeId id,bool append){if(!g_Current)return;if(!append)ClearSelection();auto* node=g_Current->m_Impl->ensureNode(id);node->m_Selected=true;g_Current->m_Impl->bringToFront(node);g_Current->m_Impl->selectionChanged=true;} void SelectLink(LinkId id,bool append){if(!g_Current)return;if(!append)ClearSelection();g_Current->m_Impl->ensureLink(id)->m_Selected=true;g_Current->m_Impl->selectionChanged=true;}
void DeselectNode(NodeId id){if(auto*n=g_Current?g_Current->FindNode(id):nullptr){n->m_Selected=false;g_Current->m_Impl->selectionChanged=true;}} void DeselectLink(LinkId id){if(auto*l=g_Current?g_Current->FindLink(id):nullptr){l->m_Selected=false;g_Current->m_Impl->selectionChanged=true;}}
bool DeleteNode(NodeId id){
    if(!g_Current || !id) return false;
    auto& impl=*g_Current->m_Impl;
    const auto nodeKey=key(id);
    auto it=impl.nodes.find(nodeKey);
    if(it==impl.nodes.end()) return false;
    Detail::Node* victim=it->second.get();

    std::unordered_set<uintptr_t> victimPins;
    for(const auto& [pinKey,pinPtr] : impl.pins)
        if(pinPtr && pinPtr->m_Node==victim) victimPins.insert(pinKey);

    auto pinBelongsToVictim = [&victimPins](PinId pinId) {
        return pinId && victimPins.count(key(pinId)) != 0;
    };
    auto clearPinId = [&](PinId& pinId) {
        if(pinBelongsToVictim(pinId)) pinId={};
    };

    // Links hold Pin* and pins hold Node*. Remove every backend relation before
    // freeing the node so no hit-test/render path can retain dangling pointers.
    for(auto lit=impl.links.begin(); lit!=impl.links.end(); ){
        auto* link=lit->second.get();
        const bool touches = link &&
            ((link->m_StartPin && link->m_StartPin->m_Node==victim) ||
             (link->m_EndPin   && link->m_EndPin->m_Node==victim));
        if(touches) {
            const LinkId linkId=link->m_ID;
            if(impl.hoveredLink==linkId) impl.hoveredLink={};
            if(impl.doubleLink==linkId) impl.doubleLink={};
            if(impl.contextLink==linkId) impl.contextLink={};
            if(impl.rightPressLink==linkId) impl.rightPressLink={};
            lit=impl.links.erase(lit);
        } else ++lit;
    }
    for(auto pit=impl.pins.begin(); pit!=impl.pins.end(); ){
        auto* pin=pit->second.get();
        if(pin && pin->m_Node==victim) pit=impl.pins.erase(pit); else ++pit;
    }

    clearPinId(impl.hoveredPin);
    clearPinId(impl.doublePin);
    clearPinId(impl.contextPin);
    clearPinId(impl.rightPressPin);
    const bool connectionOwnedByVictim = pinBelongsToVictim(impl.linkDragStart) ||
                                         pinBelongsToVictim(impl.linkDragCandidate) ||
                                         pinBelongsToVictim(impl.pendingNewStart) ||
                                         pinBelongsToVictim(impl.pendingNewEnd);
    if(connectionOwnedByVictim) {
        impl.linkDragStart={};
        impl.linkDragCandidate={};
        impl.pendingNewStart={};
        impl.pendingNewEnd={};
        impl.newLinkPending=false;
        impl.linkDragReleased=false;
        impl.linkDragMoved=false;
        impl.createQueryActive=false;
    }

    impl.orderedNodes.erase(std::remove(impl.orderedNodes.begin(), impl.orderedNodes.end(), victim),
                            impl.orderedNodes.end());
    impl.objects.erase(nodeKey);

    if(impl.hoveredNode==id) impl.hoveredNode={};
    if(impl.doubleNode==id) impl.doubleNode={};
    if(impl.contextNode==id) impl.contextNode={};
    if(impl.rightPressNode==id) impl.rightPressNode={};
    if(impl.resizeNode==victim) { impl.resizeNode=nullptr; impl.resizing=false; impl.resizeEdges=0; }
    if(impl.sizeAction.m_SizedNode==victim){
        impl.sizeAction.m_SizedNode=nullptr;
        impl.currentAction=nullptr;
    }
    if(!impl.dragAction.m_Objects.empty()) {
        const bool dragged = std::any_of(impl.dragAction.m_Objects.begin(), impl.dragAction.m_Objects.end(),
            [victim](Detail::Object* object){ return object && object->AsNode()==victim; });
        if(dragged){
            impl.dragAction.m_Objects.clear();
            impl.dragAction.m_IsActive=false;
            impl.dragAction.m_Clear=true;
            impl.dragging=false;
            impl.currentAction=nullptr;
        }
    }

    if (impl.plainClickCollapseNode == victim)
        impl.plainClickCollapseNode = nullptr;
    if (impl.ctrlToggleNode == victim)
        impl.ctrlToggleNode = nullptr;
    impl.nodes.erase(it);
    impl.selectionChanged=true;
    return true;
}
bool DeleteLink(LinkId id){
    if(!g_Current || !id) return false;
    auto& impl=*g_Current->m_Impl;
    if(impl.hoveredLink==id) impl.hoveredLink={};
    if(impl.doubleLink==id) impl.doubleLink={};
    if(impl.contextLink==id) impl.contextLink={};
    const bool erased=impl.links.erase(key(id))>0;
    if(erased) impl.selectionChanged=true;
    return erased;
}
bool HasAnyLinks(NodeId id){if(!g_Current)return false;for(auto&[_,l]:g_Current->m_Impl->links)if(l->m_StartPin&&l->m_EndPin&&((l->m_StartPin->m_Node&&l->m_StartPin->m_Node->m_ID==id)||(l->m_EndPin->m_Node&&l->m_EndPin->m_Node->m_ID==id)))return true;return false;}
bool HasAnyLinks(PinId id){if(!g_Current)return false;for(auto&[_,l]:g_Current->m_Impl->links)if((l->m_StartPin&&l->m_StartPin->m_ID==id)||(l->m_EndPin&&l->m_EndPin->m_ID==id))return true;return false;}
int BreakLinks(NodeId id){if(!g_Current)return 0;std::vector<uintptr_t> erase;for(auto&[k,l]:g_Current->m_Impl->links)if(l->m_StartPin&&l->m_EndPin&&((l->m_StartPin->m_Node&&l->m_StartPin->m_Node->m_ID==id)||(l->m_EndPin->m_Node&&l->m_EndPin->m_Node->m_ID==id)))erase.push_back(k);for(auto k:erase)g_Current->m_Impl->links.erase(k);return(int)erase.size();}
int BreakLinks(PinId id){if(!g_Current)return 0;std::vector<uintptr_t> erase;for(auto&[k,l]:g_Current->m_Impl->links)if((l->m_StartPin&&l->m_StartPin->m_ID==id)||(l->m_EndPin&&l->m_EndPin->m_ID==id))erase.push_back(k);for(auto k:erase)g_Current->m_Impl->links.erase(k);return(int)erase.size();}

void NavigateToContent(float){if(!g_Current)return;bool first=true;ImRect b;for(auto&[_,n]:g_Current->m_Impl->nodes)if(n->m_IsLive){if(first){b=n->m_Rect;first=false;}else b.Add(n->m_Rect);}if(!first)g_Current->NavigateTo(b,true,0);}
void NavigateToSelection(bool,float){if(!g_Current)return;bool first=true;ImRect b;for(auto&[_,n]:g_Current->m_Impl->nodes)if(n->m_Selected){if(first){b=n->m_Rect;first=false;}else b.Add(n->m_Rect);}if(!first)g_Current->NavigateTo(b,true,0);}

bool ShowNodeContextMenu(NodeId* id){if(!g_Current||!g_Current->m_Impl->contextNode)return false;if(id)*id=g_Current->m_Impl->contextNode;g_Current->m_Impl->contextNode={};return true;} bool ShowPinContextMenu(PinId* id){if(!g_Current||!g_Current->m_Impl->contextPin)return false;if(id)*id=g_Current->m_Impl->contextPin;g_Current->m_Impl->contextPin={};return true;} bool ShowLinkContextMenu(LinkId*id){if(!g_Current||!g_Current->m_Impl->contextLink)return false;if(id)*id=g_Current->m_Impl->contextLink;g_Current->m_Impl->contextLink={};return true;} bool ShowBackgroundContextMenu(){if(!g_Current||!g_Current->m_Impl->contextBackground)return false;g_Current->m_Impl->contextBackground=false;return true;}
void EnableShortcuts(bool e){if(g_Current)g_Current->m_Impl->shortcutsEnabled=e;} bool AreShortcutsEnabled(){return !g_Current||g_Current->m_Impl->shortcutsEnabled;} bool BeginShortcut(){return false;} bool AcceptCut(){return false;} bool AcceptCopy(){return false;} bool AcceptPaste(){return false;} bool AcceptDuplicate(){return false;} bool AcceptCreateNode(){return false;} int GetActionContextSize(){return 0;} int GetActionContextNodes(NodeId*,int){return 0;} int GetActionContextLinks(LinkId*,int){return 0;} void EndShortcut(){}

float GetCurrentZoom(){return g_Current?g_Current->m_Impl->zoom:1.0f;}
ImRect GetCurrentViewRect(){
    if(!g_Current) return {};
    auto& i=*g_Current->m_Impl;
    return ImRect(i.toCanvas(g_Current->m_ViewScreen.Min), i.toCanvas(g_Current->m_ViewScreen.Max));
}
void SetCurrentView(const ImVec2& centerCanvas,float requestedZoom){
    if(!g_Current) return;
    auto& i=*g_Current->m_Impl;
    const float z=std::clamp(requestedZoom,MIN_CANVAS_ZOOM,MAX_CANVAS_ZOOM);
    i.zoom=z;i.zoomTarget=z;i.zoomAnimating=false;
    const ImVec2 viewportCenter{i.canvasSize.x*0.5f,i.canvasSize.y*0.5f};
    i.pan={static_cast<double>(viewportCenter.x)-static_cast<double>(centerCanvas.x)*z,
           static_cast<double>(viewportCenter.y)-static_cast<double>(centerCanvas.y)*z};
    g_Current->m_ViewCanvas=ImRect(i.toCanvas(g_Current->m_ViewScreen.Min),i.toCanvas(g_Current->m_ViewScreen.Max));
}
int GetActiveResizeEdges(NodeId nodeId){
    if(!g_Current || !nodeId) return 0;
    auto& i=*g_Current->m_Impl;
    return i.resizeNode && i.resizeNode->m_ID==nodeId ? i.resizeEdges : 0;
}
NodeId GetHoveredNode(){return g_Current?g_Current->m_Impl->hoveredNode:NodeId{};} PinId GetHoveredPin(){return g_Current?g_Current->m_Impl->hoveredPin:PinId{};} LinkId GetHoveredLink(){return g_Current?g_Current->m_Impl->hoveredLink:LinkId{};} NodeId GetDoubleClickedNode(){return g_Current?std::exchange(g_Current->m_Impl->doubleNode,NodeId{}):NodeId{};} PinId GetDoubleClickedPin(){return g_Current?std::exchange(g_Current->m_Impl->doublePin,PinId{}):PinId{};} LinkId GetDoubleClickedLink(){return g_Current?std::exchange(g_Current->m_Impl->doubleLink,LinkId{}):LinkId{};}
bool IsBackgroundClicked(){return g_Current&&g_Current->m_Impl->backgroundClicked;} bool IsBackgroundDoubleClicked(){return g_Current&&g_Current->m_Impl->backgroundDoubleClicked;} ImGuiMouseButton GetBackgroundClickButtonIndex(){return g_Current?g_Current->m_Impl->backgroundClickButton:ImGuiMouseButton_Left;} ImGuiMouseButton GetBackgroundDoubleClickButtonIndex(){return g_Current?g_Current->m_Impl->backgroundDoubleClickButton:ImGuiMouseButton_Left;}
bool GetLinkPins(LinkId id,PinId*a,PinId*b){auto*l=g_Current?g_Current->FindLink(id):nullptr;if(!l||!l->m_StartPin||!l->m_EndPin)return false;if(a)*a=l->m_StartPin->m_ID;if(b)*b=l->m_EndPin->m_ID;return true;} bool PinHadAnyLinks(PinId id){return HasAnyLinks(id);} ImVec2 GetScreenSize(){return g_Current?g_Current->m_Impl->canvasSize:ImVec2{};} ImVec2 ScreenToCanvas(const ImVec2&p){return g_Current?g_Current->m_Impl->toCanvas(p):p;} ImVec2 CanvasToScreen(const ImVec2&p){return g_Current?g_Current->m_Impl->toScreen(p):p;}
int GetNodeCount(){return g_Current?(int)g_Current->m_Impl->nodes.size():0;} int GetOrderedNodeIds(NodeId*out,int size){if(!g_Current)return 0;auto nodes=g_Current->m_Impl->orderedNodes;std::stable_sort(nodes.begin(),nodes.end(),[](auto*a,auto*b){
    if (std::abs(a->effectiveZ()-b->effectiveZ())>1e-5f) return a->effectiveZ()<b->effectiveZ();
    return a->m_SubmitOrder<b->m_SubmitOrder;
});int n=0;for(auto*v:nodes)if(v&&v->m_IsLive){if(n<size)out[n]=v->m_ID;++n;}return std::min(n,size);}

bool GetNodeBounds(NodeId id,ImRect*out){auto*n=g_Current?g_Current->FindNode(id):nullptr;if(!n||!n->m_IsLive)return false;if(out)*out=n->m_Rect;return true;} bool GetPinBounds(PinId id,ImRect*out){auto*p=g_Current?g_Current->FindPin(id):nullptr;if(!p||!p->m_IsLive)return false;if(out)*out=p->m_Rect;return true;} bool GetPinPivot(PinId id,ImVec2*out){auto*p=g_Current?g_Current->FindPin(id):nullptr;if(!p||!p->m_IsLive)return false;if(out)*out=p->m_Pivot.GetCenter();return true;} bool GetLinkEndpoints(LinkId id,ImVec2*a,ImVec2*b){auto*l=g_Current?g_Current->FindLink(id):nullptr;if(!l||!l->m_IsLive||!l->m_StartPin||!l->m_EndPin)return false;if(a){*a=l->m_StartPin->m_Pivot.GetCenter();a->y+=LINK_ANCHOR_Y_OFFSET;}if(b){*b=l->m_EndPin->m_Pivot.GetCenter();b->y+=LINK_ANCHOR_Y_OFFSET;}return true;}
bool GetLinkOrderProbes(LinkId id,ImVec2*a,ImVec2*b){auto*l=g_Current?g_Current->FindLink(id):nullptr;if(!l||!l->m_IsLive||!l->m_HasOrderProbes)return false;if(a)*a=l->m_StartOrderProbe;if(b)*b=l->m_EndOrderProbe;return true;}
const std::vector<Detail::RenderEvent>& GetRenderEvents(){static std::vector<Detail::RenderEvent> empty;return g_Current?g_Current->m_Events:empty;}
bool GetCreatePreviewStyle(ImVec4* color,float* thickness){if(!g_Current)return false;auto&i=*g_Current->m_Impl;if(color)*color=i.createPreviewColor;if(thickness)*thickness=i.createPreviewThickness;return bool(i.linkDragStart)||i.newLinkPending||i.linkDragReleased;}

} // namespace ax::NodeEditor
