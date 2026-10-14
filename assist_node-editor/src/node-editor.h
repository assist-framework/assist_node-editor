#pragma once

// ASSIST-owned node canvas compatibility facade.
//
// The historical plugin exposed ax::NodeEditor (imgui-node-editor).  ASSIST now
// implements the subset it actually uses directly on top of Dear ImGui so node,
// pin and link geometry is deterministic and inspectable after rendering.

#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include <imgui.h>
#include <imgui_internal.h>

#include <cstdint>
#include <type_traits>
#include <utility>
#include <vector>

namespace ax::NodeEditor {

namespace Details {

template <typename T, typename Tag>
struct SafeType {
    SafeType(T t) : m_Value(std::move(t)) {}
    SafeType(const SafeType&) = default;
    SafeType& operator=(const SafeType&) = default;
    explicit operator T() const { return Get(); }
    T Get() const { return m_Value; }
private:
    T m_Value;
};

template <typename Tag>
struct SafePointerType : SafeType<uintptr_t, Tag> {
    static const Tag Invalid;
    using SafeType<uintptr_t, Tag>::SafeType;
    SafePointerType() : SafePointerType(Invalid) {}
    template <typename T = void> explicit SafePointerType(T* ptr)
        : SafePointerType(reinterpret_cast<uintptr_t>(ptr)) {}
    template <typename T = void> T* AsPointer() const
        { return reinterpret_cast<T*>(this->Get()); }
    explicit operator bool() const { return *this != Invalid; }
};

template <typename Tag>
const Tag SafePointerType<Tag>::Invalid = {0};

template <typename Tag>
inline bool operator==(const SafePointerType<Tag>& a, const SafePointerType<Tag>& b)
    { return a.Get() == b.Get(); }
template <typename Tag>
inline bool operator!=(const SafePointerType<Tag>& a, const SafePointerType<Tag>& b)
    { return !(a == b); }
template <typename Tag>
inline bool operator<(const SafePointerType<Tag>& a, const SafePointerType<Tag>& b)
    { return a.Get() < b.Get(); }

} // namespace Details

struct NodeId final : Details::SafePointerType<NodeId> { using SafePointerType::SafePointerType; };
struct LinkId final : Details::SafePointerType<LinkId> { using SafePointerType::SafePointerType; };
struct PinId  final : Details::SafePointerType<PinId>  { using SafePointerType::SafePointerType; };

enum class PinKind { Input, Output };
enum class FlowDirection { Forward, Backward };
enum class CanvasSizeMode { FitVerticalView, FitHorizontalView, CenterOnly };

enum class SaveReasonFlags : uint32_t {
    None = 0, Navigation = 1u << 0, Position = 1u << 1, Size = 1u << 2,
    Selection = 1u << 3, AddNode = 1u << 4, RemoveNode = 1u << 5, User = 1u << 6
};
inline SaveReasonFlags operator|(SaveReasonFlags a, SaveReasonFlags b)
    { return static_cast<SaveReasonFlags>(static_cast<uint32_t>(a) | static_cast<uint32_t>(b)); }

using ConfigSaveSettings     = bool   (*)(const char*, size_t, SaveReasonFlags, void*);
using ConfigLoadSettings     = size_t (*)(char*, void*);
using ConfigSaveNodeSettings = bool   (*)(NodeId, const char*, size_t, SaveReasonFlags, void*);
using ConfigLoadNodeSettings = size_t (*)(NodeId, char*, void*);
using ConfigSession          = void   (*)(void*);

struct Config {
    const char* SettingsFile = nullptr;
    ConfigSession BeginSaveSession = nullptr;
    ConfigSession EndSaveSession = nullptr;
    ConfigSaveSettings SaveSettings = nullptr;
    ConfigLoadSettings LoadSettings = nullptr;
    ConfigSaveNodeSettings SaveNodeSettings = nullptr;
    ConfigLoadNodeSettings LoadNodeSettings = nullptr;
    void* UserPointer = nullptr;
    ImVector<float> CustomZoomLevels;
    CanvasSizeMode canvasSizeMode = CanvasSizeMode::CenterOnly;
    int DragButtonIndex = 0;
    int SelectButtonIndex = 0;
    int NavigateButtonIndex = 1; // right-drag pans; right-click still opens context menu
    int ContextMenuButtonIndex = 1;
    bool EnableSmoothZoom = true;
    float SmoothZoomPower = 1.3f;
};

enum StyleColor {
    StyleColor_Bg,
    StyleColor_Grid,
    StyleColor_NodeBg,
    StyleColor_NodeBorder,
    StyleColor_HovNodeBorder,
    StyleColor_SelNodeBorder,
    StyleColor_NodeSelRect,
    StyleColor_NodeSelRectBorder,
    StyleColor_HovLinkBorder,
    StyleColor_SelLinkBorder,
    StyleColor_HighlightLinkBorder,
    StyleColor_LinkSelRect,
    StyleColor_LinkSelRectBorder,
    StyleColor_PinRect,
    StyleColor_PinRectBorder,
    StyleColor_Flow,
    StyleColor_FlowMarker,
    StyleColor_GroupBg,
    StyleColor_GroupBorder,
    StyleColor_Count
};

enum StyleVar {
    StyleVar_NodePadding,
    StyleVar_NodeRounding,
    StyleVar_NodeBorderWidth,
    StyleVar_HoveredNodeBorderWidth,
    StyleVar_SelectedNodeBorderWidth,
    StyleVar_PinRounding,
    StyleVar_PinBorderWidth,
    StyleVar_LinkStrength,
    StyleVar_SourceDirection,
    StyleVar_TargetDirection,
    StyleVar_ScrollDuration,
    StyleVar_FlowMarkerDistance,
    StyleVar_FlowSpeed,
    StyleVar_FlowDuration,
    StyleVar_PivotAlignment,
    StyleVar_PivotSize,
    StyleVar_PivotScale,
    StyleVar_PinCorners,
    StyleVar_PinRadius,
    StyleVar_PinArrowSize,
    StyleVar_PinArrowWidth,
    StyleVar_GroupRounding,
    StyleVar_GroupBorderWidth,
    StyleVar_HighlightConnectedLinks,
    StyleVar_SnapLinkToPinDir,
    StyleVar_HoveredNodeBorderOffset,
    StyleVar_SelectedNodeBorderOffset,
    StyleVar_Count
};

struct Style {
    ImVec4 NodePadding{8,8,8,8};
    float NodeRounding = 8.0f;
    float NodeBorderWidth = 1.5f;
    float HoveredNodeBorderWidth = 2.5f;
    float HoverNodeBorderOffset = 0.0f;
    float SelectedNodeBorderWidth = 3.0f;
    float SelectedNodeBorderOffset = 0.0f;
    float PinRounding = 4.0f;
    float PinBorderWidth = 0.0f;
    float LinkStrength = 90.0f;
    ImVec2 SourceDirection{1,0};
    ImVec2 TargetDirection{-1,0};
    float ScrollDuration = 0.25f;
    float FlowMarkerDistance = 30.0f;
    float FlowSpeed = 150.0f;
    float FlowDuration = 2.0f;
    ImVec2 PivotAlignment{0.5f,0.5f};
    ImVec2 PivotSize{0,0};
    ImVec2 PivotScale{1,1};
    float PinCorners = static_cast<float>(ImDrawFlags_RoundCornersAll);
    float PinRadius = 0.0f;
    float PinArrowSize = 0.0f;
    float PinArrowWidth = 0.0f;
    float GroupRounding = 6.0f;
    float GroupBorderWidth = 1.0f;
    float HighlightConnectedLinks = 0.0f;
    float SnapLinkToPinDir = 0.0f;
    ImVec4 Colors[StyleColor_Count];

    Style();
};

namespace Detail {

struct EditorContext;

struct Node {
    NodeId m_ID;
    ImVec2 m_Position{0,0};
    ImVec2 m_Size{0,0};
    ImRect m_Rect{};
    ImVec2 m_RequestedSize{0,0};
    bool m_HasRequestedSize = false;
    // Structural Z is supplied by ASSIST (contexts -> children).  User Z bias
    // is independent and survives those structural updates so selecting a node
    // can bring it to the front without destroying hierarchy depth.
    float m_Z = 0.0f;
    float m_UserZBias = 0.0f;
    std::uint64_t m_SubmitOrder = 0;
    float effectiveZ() const { return m_Z + m_UserZBias; }
    bool m_IsLive = false;
    bool m_IsGroup = false;
    bool m_Invisible = false; // interaction-only helper (e.g. resize proxy)
    // Ordinary FrameNode records resolve their exact visual rectangle before
    // BeginNode(). When true, that rectangle is authoritative for this frame:
    // EndNode must neither grow nor redraw it in a lower channel.
    bool m_InlineVisualSubmitted = false;
    bool m_Selected = false;
    explicit Node(NodeId id = {}) : m_ID(id) {}
    NodeId ID() const { return m_ID; }
};

struct Pin {
    PinId m_ID;
    Node* m_Node = nullptr;
    PinKind m_Kind = PinKind::Input;
    ImRect m_Rect{};
    ImRect m_Pivot{};
    ImRect m_HitRect{};
    bool m_HasExplicitRect = false;
    bool m_HasExplicitPivot = false;
    bool m_IsLive = false;
    bool m_Selected = false;
    explicit Pin(PinId id = {}) : m_ID(id) {}
};

struct Link {
    LinkId m_ID;
    Pin* m_StartPin = nullptr;
    Pin* m_EndPin = nullptr;
    ImVec4 m_Color{1,1,1,1};
    float m_Thickness = 1.0f;
    // Canvas-space points sampled a fixed visual distance from each endpoint
    // along the actual rendered route.  Pin ordering uses these probes so its
    // decision matches the cable curvature the user sees, not just endpoint Y.
    ImVec2 m_StartOrderProbe{};
    ImVec2 m_EndOrderProbe{};
    bool m_HasOrderProbes = false;
    bool m_IsLive = false;
    bool m_Selected = false;
    explicit Link(LinkId id = {}) : m_ID(id) {}
};

struct Object {
    Node* m_Node = nullptr;
    Node* AsNode() { return m_Node; }
    const Node* AsNode() const { return m_Node; }
    void UpdateDrag(const ImVec2& delta);
};

struct DragAction;
struct SizeAction;

struct EditorAction {
    virtual ~EditorAction() = default;
    virtual DragAction* AsDrag() { return nullptr; }
    virtual SizeAction* AsSize() { return nullptr; }
};

struct DragAction : EditorAction {
    std::vector<Object*> m_Objects;
    bool m_IsActive = false;
    bool m_Clear = false;
    DragAction* AsDrag() override { return this; }
};

struct SizeAction : EditorAction {
    Node* m_SizedNode = nullptr;
    SizeAction* AsSize() override { return this; }
};

struct NodeBuilder {
    bool m_IsGroup = false;
    ImRect m_GroupBounds{};
};

struct RenderEvent {
    enum class Type { NodePressed, NodeReleased, NodeDoubleClicked, PinPressed, PinReleased,
                      LinkPressed, BackgroundPressed, NodeDragged, NodeResized };
    Type type = Type::BackgroundPressed;
    NodeId node{};
    PinId pin{};
    LinkId link{};
    ImVec2 canvasPosition{0,0};
};

struct EditorContext {
    explicit EditorContext(const Config* config = nullptr);
    ~EditorContext();

    const ImRect& GetRect() const { return m_ViewScreen; }
    const ImRect& GetViewRect() const { return m_ViewCanvas; }
    void NavigateTo(const ImRect& bounds, bool zoomIn = true, float duration = 0.0f);
    void FindLinksForNode(NodeId id, std::vector<Link*>& out);
    EditorAction* GetCurrentAction();
    NodeBuilder& GetNodeBuilder() { return m_NodeBuilder; }
    Node* FindNode(NodeId id);
    Pin* FindPin(PinId id);
    Link* FindLink(LinkId id);
    int CountLiveNodes() const;
    int CountLivePins() const;
    const std::vector<RenderEvent>& Events() const { return m_Events; }

    // Public only so the ASSIST compatibility layer can remain header-light.
    struct Impl;
    Impl* m_Impl = nullptr;
    ImRect m_ViewScreen{};
    ImRect m_ViewCanvas{};
    NodeBuilder m_NodeBuilder{};
    std::vector<RenderEvent> m_Events;
};

} // namespace Detail

using EditorContext = Detail::EditorContext;

void SetCurrentEditor(EditorContext* ctx);
EditorContext* GetCurrentEditor();
EditorContext* CreateEditor(const Config* config = nullptr);
void DestroyEditor(EditorContext* ctx);
const Config& GetConfig(EditorContext* ctx = nullptr);

Style& GetStyle();
const char* GetStyleColorName(StyleColor colorIndex);
void PushStyleColor(StyleColor colorIndex, const ImVec4& color);
void PopStyleColor(int count = 1);
void PushStyleVar(StyleVar varIndex, float value);
void PushStyleVar(StyleVar varIndex, const ImVec2& value);
void PushStyleVar(StyleVar varIndex, const ImVec4& value);
void PopStyleVar(int count = 1);

void Begin(const char* id, const ImVec2& size = ImVec2(0,0));
void End();
// Resolve hover/click/drag/zoom against the geometry submitted so far.
// NodeView calls this after nodes/links are drawn and before menus/create logic.
void ProcessInteractions();
// Overlay widgets can consume the mouse without allowing the canvas beneath
// them to start a drag/resize/link gesture in the same frame.
void BlockInteractionsForCurrentFrame();
void BeginNode(NodeId id);
void BeginPin(PinId id, PinKind kind);
void PinRect(const ImVec2& a, const ImVec2& b);
void PinPivotRect(const ImVec2& a, const ImVec2& b);
void PinPivotSize(const ImVec2& size);
void PinPivotScale(const ImVec2& scale);
void PinPivotAlignment(const ImVec2& alignment);
void EndPin();
void Group(const ImVec2& size);
void EndNode();

bool BeginGroupHint(NodeId nodeId);
ImVec2 GetGroupMin();
ImVec2 GetGroupMax();
ImDrawList* GetHintForegroundDrawList();
ImDrawList* GetHintBackgroundDrawList();
void EndGroupHint();
ImDrawList* GetNodeBackgroundDrawList(NodeId nodeId);

bool Link(LinkId id, PinId startPinId, PinId endPinId,
          const ImVec4& color = ImVec4(1,1,1,1), float thickness = 1.0f);
void Flow(LinkId linkId, FlowDirection direction = FlowDirection::Forward);

bool BeginCreate(const ImVec4& color = ImVec4(1,1,1,1), float thickness = 1.0f);
bool QueryNewLink(PinId* startId, PinId* endId);
bool QueryNewLink(PinId* startId, PinId* endId, const ImVec4& color, float thickness = 1.0f);
bool QueryNewNode(PinId* pinId);
bool QueryNewNode(PinId* pinId, const ImVec4& color, float thickness = 1.0f);
bool AcceptNewItem();
bool AcceptNewItem(const ImVec4& color, float thickness = 1.0f);
void RejectNewItem();
void RejectNewItem(const ImVec4& color, float thickness = 1.0f);
void EndCreate();

bool BeginDelete();
bool QueryDeletedLink(LinkId* linkId, PinId* startId = nullptr, PinId* endId = nullptr);
bool QueryDeletedNode(NodeId* nodeId);
bool AcceptDeletedItem(bool deleteDependencies = true);
void RejectDeletedItem();
void EndDelete();

void SetNodePosition(NodeId nodeId, const ImVec2& editorPosition);
void SetNodeSize(NodeId nodeId, const ImVec2& size);
void SetNodeInvisible(NodeId nodeId, bool invisible = true);
// Explicitly update a node's presentation role on fold/unfold without
// changing legacy Group() callers, which may set this during BeginNode().
void SetNodeIsGroup(NodeId nodeId, bool isGroup);
void SetGroupSize(NodeId nodeId, const ImVec2& size);
ImVec2 GetNodePosition(NodeId nodeId);
ImVec2 GetNodeSize(NodeId nodeId);
void CenterNodeOnScreen(NodeId nodeId);
void SetNodeZPosition(NodeId nodeId, float z);
float GetNodeZPosition(NodeId nodeId);
void RestoreNodeState(NodeId nodeId);

void Suspend();
void Resume();
bool IsSuspended();
bool IsActive();

bool HasSelectionChanged();
int GetSelectedObjectCount();
int GetSelectedNodes(NodeId* nodes, int size);
int GetSelectedLinks(LinkId* links, int size);
bool IsNodeSelected(NodeId nodeId);
bool IsLinkSelected(LinkId linkId);
void ClearSelection();
void SelectNode(NodeId nodeId, bool append = false);
void SelectLink(LinkId linkId, bool append = false);
void DeselectNode(NodeId nodeId);
void DeselectLink(LinkId linkId);

bool DeleteNode(NodeId nodeId);
bool DeleteLink(LinkId linkId);
bool HasAnyLinks(NodeId nodeId);
bool HasAnyLinks(PinId pinId);
int BreakLinks(NodeId nodeId);
int BreakLinks(PinId pinId);

void NavigateToContent(float duration = -1.0f);
void NavigateToSelection(bool zoomIn = false, float duration = -1.0f);

bool ShowNodeContextMenu(NodeId* nodeId);
bool ShowPinContextMenu(PinId* pinId);
bool ShowLinkContextMenu(LinkId* linkId);
bool ShowBackgroundContextMenu();

void EnableShortcuts(bool enable);
bool AreShortcutsEnabled();
bool BeginShortcut();
bool AcceptCut();
bool AcceptCopy();
bool AcceptPaste();
bool AcceptDuplicate();
bool AcceptCreateNode();
int GetActionContextSize();
int GetActionContextNodes(NodeId* nodes, int size);
int GetActionContextLinks(LinkId* links, int size);
void EndShortcut();

float GetCurrentZoom();
// Exact view-state helpers used by ASSIST to remember one camera per context.
// The center is expressed in logical canvas coordinates; zoom is clamped to the
// same range as wheel/navigation zoom.
ImRect GetCurrentViewRect();
void SetCurrentView(const ImVec2& centerCanvas, float zoom);
// Returns the exact resize edge mask currently owned by `nodeId`:
// bit 0/1/2/3 = left/top/right/bottom. This lets the application use the very
// same hit-test that produced the resize cursor/SizeAction.
int GetActiveResizeEdges(NodeId nodeId);
NodeId GetHoveredNode();
PinId GetHoveredPin();
LinkId GetHoveredLink();
NodeId GetDoubleClickedNode();
PinId GetDoubleClickedPin();
LinkId GetDoubleClickedLink();
bool IsBackgroundClicked();
bool IsBackgroundDoubleClicked();
ImGuiMouseButton GetBackgroundClickButtonIndex();
ImGuiMouseButton GetBackgroundDoubleClickButtonIndex();
bool GetLinkPins(LinkId linkId, PinId* startPinId, PinId* endPinId);
bool PinHadAnyLinks(PinId pinId);
ImVec2 GetScreenSize();
ImVec2 ScreenToCanvas(const ImVec2& pos);
ImVec2 CanvasToScreen(const ImVec2& pos);
int GetNodeCount();
int GetOrderedNodeIds(NodeId* nodes, int size);

// ASSIST-specific deterministic render introspection. Coordinates are in the
// logical canvas space, after the actual ImGui frame has been rendered.
bool GetNodeBounds(NodeId nodeId, ImRect* bounds);
bool GetPinBounds(PinId pinId, ImRect* bounds);
bool GetPinPivot(PinId pinId, ImVec2* center);
bool GetLinkEndpoints(LinkId linkId, ImVec2* start, ImVec2* end);
bool GetLinkOrderProbes(LinkId linkId, ImVec2* startProbe, ImVec2* endProbe);
const std::vector<Detail::RenderEvent>& GetRenderEvents();
// Diagnostic/test hook for the current connection preview feedback.
bool GetCreatePreviewStyle(ImVec4* color, float* thickness);

} // namespace ax::NodeEditor

namespace ed = ax::NodeEditor;
