#pragma once

#include <node-editor.h>
#include <assist/core/type/Vec.h>
#include <assist/visual/NodeLayout.h>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <deque>
#include <memory>
#include <functional>
#include <array>

namespace assist::core {

class BaseNode;
class ContainerContext;
class InternalDataOwner;
class BaseConnectable;
class BaseLocalTask;
class SignalContainer;
class BaseInternalSignal;
class Allocator;

}

namespace assist::visual {

class BaseNodeGui;
class NodePinGui;
class BaseExternalNodePin;
class BaseSocket;
class LinkGui;
class BaseNodeViewer;
class NodeView;
class BaseWidget;
class NodeActionGui;
class ContextNodeGui;
class EditorFrameGraph;
struct FrameNode;

enum class FramePinLayout : std::uint8_t {
    None,
    Interface,
    InOutLabel,
    BareInOut,
    InputLabel,
    OutputLabel,
    OutputOnly,
    Task,
    External
};

/// Logical projections supported by the editor presentation layer.
/// Mixed preserves the historical editor. DataFlow and TaskFlow are deliberately
/// separate so the same resolved frame can feed two independent canvases.

enum class GraphProjection : std::uint8_t {
    Mixed,
    DataFlow,
    TaskFlow
};

enum class GraphDomain : std::uint8_t {
    None      = 0,
    Data      = 1 << 0,
    Task      = 1 << 1,
    Container = 1 << 2
};

constexpr GraphDomain operator|(GraphDomain lhs, GraphDomain rhs) {
    return static_cast<GraphDomain>(
        static_cast<std::uint8_t>(lhs) | static_cast<std::uint8_t>(rhs));
}

constexpr GraphDomain& operator|=(GraphDomain& lhs, GraphDomain rhs) {
    lhs = lhs | rhs;
    return lhs;
}

constexpr bool hasDomain(GraphDomain value, GraphDomain flag) {
    return (static_cast<std::uint8_t>(value) & static_cast<std::uint8_t>(flag)) != 0;
}

struct FramePin {
    // Resolved, non-owning references. No factory lookup is needed while drawing.
    core::InternalDataOwner* model = nullptr;
    NodePinGui* gui = nullptr;
    BaseExternalNodePin* externalGui = nullptr;
    FrameNode* ownerNode = nullptr; // Actual presentation owner, not a proxy aggregate
    GraphDomain domain = GraphDomain::None;
    // View-only pins (for example Data View aliases) are not indexed in the
    // model-backed EditorFrameGraph, but still participate in Data/Mixed draw.
    bool presentationOnly = false;
    bool multiplexMember = false;
    bool multiplexEndpoint = false;
    FramePinLayout layout = FramePinLayout::None;
    std::string label;
    BaseSocket* inputSocket = nullptr;
    BaseSocket* outputSocket = nullptr;
    core::BaseLocalTask* task = nullptr;
    std::vector<FramePin*> taskInputs;
    std::vector<FramePin*> taskOutputs;
    std::vector<core::InternalDataOwner*> taskInputModels;
    std::vector<core::InternalDataOwner*> taskOutputModels;

    float draw(BaseNodeViewer* view, unsigned width) const;
    static void drawSocket(BaseNodeViewer* view, BaseSocket* socket);
    static void drawSocketInsight(BaseSocket* socket);
    static void drawSignalInsight(core::SignalContainer* container);
    static void drawSocketMenu(BaseSocket* socket);
    static void drawSocketMenuContents(BaseSocket* socket);
    static void socketDoubleClick(BaseSocket* socket);
    static void drawSocketIcon(const BaseSocket& socket);
    static void drawExportedSocket(BaseNodeViewer* view, BaseSocket* socket, ed::PinKind kind);
    static void drawExternalIcon(BaseExternalNodePin* pin);
    // Explicit draw-list overload for viewport overlays rendered above the
    // node-editor child window, whose parent draw-list is composited beneath it.
    static void drawExternalIcon(BaseExternalNodePin* pin, ImDrawList* drawList,
                                 const ImRect& rect);
    static void drawExternalInsight(BaseExternalNodePin* pin);
    static void drawExternalMenu(BaseExternalNodePin* pin);
    static void drawExternalMenuContents(BaseExternalNodePin* pin);
    static void drawExternalTooltip(BaseNodeViewer* view, BaseExternalNodePin* pin);
    static double drawList(BaseNodeViewer* view, const std::vector<FramePin*>& pins, float width,
                           const std::vector<FramePin*>* signalPins = nullptr,
                           bool compactDataRows = false);
    static double drawInternalSignalList(BaseNodeViewer* view, const std::vector<FramePin*>& pins, float width);
    float drawGrouped(BaseNodeViewer* view, float width, bool input) const;
    void drawExpanded(BaseNodeViewer* view, float x, float y, float parentZ) const;
    void collectLinks(std::unordered_set<LinkGui*>& links) const;
};

/**

 * Complete transient presentation of one editor node.

 *

 * A FrameNode is rebuilt at the beginning of every editor frame from the

 * persistent NodeGui objects.  It owns no model data: NodeGui remains the

 * source of truth for saved position, size, expansion and visibility.  In the

 * opposite direction, drawing writes measured position and size back to the

 * NodeGui so serialization keeps the latest user-visible geometry.

 *

 * NodeGui::buildFrame() may only configure this structure (layout, pins,

 * children, labels and policy).  All ImGui/canvas calls live in

 * FrameNode, FramePin or FrameLink.  TreeRoot/TreeBranch/TreeLeaf are data

 * variants rendered by this same class; they are not renderer subclasses.

 */

struct FrameNode {

    EditorFrameGraph* graph = nullptr;

    core::BaseNode* model = nullptr;

    BaseNodeGui* gui = nullptr;

    NodeActionGui* actionGui = nullptr;

    FrameNode* parent = nullptr;

    FrameNodeLayout layout = FrameNodeLayout::NoLayout;

    GraphDomain domain = GraphDomain::None;

    /// Attached presentation hierarchy. It may differ from model ownership.

    std::vector<FrameNode*> children;

    /// Every pin belonging to this presentation record (link collection).

    std::vector<FramePin*> pins;

    /// Pins rendered directly in this node, before classification below.

    std::vector<FramePin*> directPins;

    /// Exported boundary pins of a context.

    std::vector<FramePin*> contextInputs;

    std::vector<FramePin*> contextOutputs;

    // Presentation-only views of existing SofaRoot export pins whose targets
    // are hidden beneath a folded/hidden SOFA descendant.
    std::vector<FramePin*> hiddenSofaInputProxies;
    std::vector<FramePin*> hiddenSofaOutputProxies;

    // An expanded SofaRoot still exposes public proxies, but each one is
    // drawn by its deepest visible SOFA descendant when possible. Keep the
    // original records for link discovery while filtering the root's
    // displayed boundary in every presentation mode.
    bool filterSofaGraphBoundary = false;
    std::vector<FramePin*> sofaGraphInputProxies;
    std::vector<FramePin*> sofaGraphOutputProxies;

    // Render-policy marker: a preview can reveal links that cross an
    // explicit folded SOFA proxy boundary without revealing unrelated
    // internal links of ordinary ASSIST groups.
    bool sofaPresentation = false;

    bool hasHiddenSofaExports() const {
        return !hiddenSofaInputProxies.empty() || !hiddenSofaOutputProxies.empty();
    }
    const std::vector<FramePin*>& boundaryInputsForDraw() const;
    const std::vector<FramePin*>& boundaryOutputsForDraw() const;

    /// Stable draw lists produced by finalizePins/prepareDrawLists.

    std::vector<FramePin*> inoutPins;

    std::vector<FramePin*> inputPins;

    std::vector<FramePin*> outputPins;

    std::vector<FramePin*> taskPins;

    std::vector<FramePin*> headerPins;

    // TaskFlow normally derives synthetic internal-signal rows from directPins.
    // Aggregate boundaries can restrict that surface to explicit public pins.
    std::vector<FramePin*> signalSourcePins;
    bool restrictSignalSources = false;
    bool includeForcedSignalSources = false;

    // Group/SOFA aggregate nodes can stay boundary-only in the Signals view
    // even when their persistent Data/Mixed representation is expanded.
    bool taskProjectionShowsChildren = true;

    BaseWidget* widget = nullptr;

    // Data nodes remain compact rows in a tree. Their value editor is still
    // available in graph layout and through the inspector, but a TreeView row
    // must not grow a disclosure control or a resize surface.
    bool allowTreeWidget = true;
    bool allowTreeResize = true;

    ed::NodeId frameId;

    // Presentation-only free position for a component lifted out of a group
    // by Ctrl-drag. The model remains in its original context until release.
    bool floatingGroupDrag = false;
    Vec2d floatingGroupPosition{0.0, 0.0};

    ed::NodeId placeholderId;

    std::string title;

    std::string subtitle;

    // Context/group rows keep their class name visible even in the compact
    // tree presentation. Ordinary compact children retain the one-line form.
    bool showCompactSubtitle = false;

    bool detached = false;

    bool configured = false;
    // True only when this record represents the context currently opened in
    // the Node Editor: it must expose children even if its own GUI is folded.
    bool forceChildren = false;
    // Children of a collapsed SOFA aggregate can be deliberately omitted from
    // this frame. Such a record is still a *branch*: it must draw exported
    // boundary sockets and use its compact, not its expanded, dimensions.
    bool childrenPruned = false;

    /// Rendering options resolved by NodeGui::buildFrame. FrameNode never

    /// discovers GUI subclasses during drawing.

    bool contextCanvas = false;

    bool expandable = false;

    bool expanded = true;

    std::function<void(bool)> setExpanded;

    std::function<Vec4f(BaseNodeViewer*)> resolveColor;

    std::function<void(BaseNodeViewer*)> fitChildren;

    std::function<void(BaseNodeViewer*)> drawResize;

    std::function<void(BaseNodeViewer*, ImVec2, ImVec2)> drawContextResize;

    std::function<void(Vec2d)> translatePersistent;

    std::function<void()> beginDraw;

    std::vector<BaseSocket*> externalInputs;

    std::vector<BaseSocket*> externalOutputs;

    // Optional interface pin rendered in the node header.
    FramePin* interfacePin = nullptr;

    /// Presentation-only records owned for exactly this EditorFrameGraph frame.

    std::vector<std::unique_ptr<FrameNode>> ownedChildren;

    std::vector<std::unique_ptr<FramePin>> ownedPins;

    std::vector<std::string> tooltipLines;

    std::vector<core::SignalContainer*> tooltipSignals;
    core::Allocator* tooltipOwner = nullptr;

    /// Single layout-independent header renderer. Layout code controls only
    /// placement/width; pins, labels and expansion behavior stay identical.
    float drawHeader(BaseNodeViewer* view, float width,
                     bool* requestedExpanded = nullptr,
                     bool* expansionControlHovered = nullptr,
                     const char* titleOverride = nullptr,
                     const char* subtitleOverride = nullptr,
                     bool drawExpansion = true,
                     bool drawHeaderPins = true) const;

    void draw(BaseNodeViewer* view) const;

    // Widgets are rendered a second time as screen-space overlays after the
    // canvas nodes. This keeps Dear ImGui text/controls in one screen-space
    // coordinate system while the node rectangle remains canvas-owned.
    void renderWidget(int tabsY, BaseNodeViewer* view) const;

    // The implementation file still contains the obsolete inline widget call.
    // It is renamed at inclusion time so the real post-node screen overlay below
    // remains the only widget renderer; node/group drawing itself is direct.
    void renderWidgetLegacyNoop(int tabsY, BaseNodeViewer* view) const;

    void requestTooltip(BaseNodeViewer* view) const;

    void collectLinks(std::unordered_set<LinkGui*>& links) const;

    double drawPins(BaseNodeViewer* view, bool tasks) const;

    double drawDataAndExportedPins(BaseNodeViewer* view, float width) const;

    void drawChildren(BaseNodeViewer* view, Vec2d offset) const;

    void drawExportedPins(BaseNodeViewer* view) const;

    void drawBoundaryIcons(BaseNodeViewer* view, ImVec2 position, bool inputs) const;

    void drawBoundaryAnchors(BaseNodeViewer* view, ImVec2 position, bool inputs) const;

    FrameNode& addChild(FrameNodeLayout childLayout, BaseNodeGui* childGui,

                        NodeActionGui* childAction = nullptr);

    FramePin* addPin(core::InternalDataOwner* owner, bool direct = true, bool header = false);

    void finalizePins();

    std::vector<FramePin*> resolvedSignalPins() const;
    bool childrenVisible(GraphProjection projection) const;

    // Full native visual extent of an expanded ChildCanvas. The NodeEditor
    // backend intentionally keeps a smaller rectangle for interaction.
    // Layout and diagnostics must use the actual painted group instead.
    ImVec2 renderedVisualSize() const {
        return m_hasVisualNodeSize ? m_visualNodeSize : ImVec2(0.0f, 0.0f);
    }

private:

    // Expanded ChildCanvas nodes deliberately have two rectangles: the full
    // visual group rectangle and a compact backend interaction rectangle. Keep
    // the visual extent on the transient FrameNode that owns the presentation
    // instead of in a global node-editor compatibility cache.
    ImVec2 visualNodeSize() const;
    void setVisualNodeSize(const ImVec2& size) const;
    void clearVisualNodeSize() const;
    mutable ImVec2 m_visualNodeSize{0.0f, 0.0f};
    mutable bool m_hasVisualNodeSize = false;

    /// Measures one shared SOFA tree column; indentation is included in the

    /// required column width and later subtracted from each child's body width.

    double measureTreeContentWidth(double indent = 0.0) const;

    /// Intrinsic collapsed height.  Unlike p_size this is renderer-owned and
    /// includes every visible data/task row, so a fresh node can never start at
    /// zero height.
    double measureCompactContentHeight() const;
    // Transient header-only size; leaves model geometry/expansion untouched.
    Vec2d measureFoldedChildSize() const;
    void drawCompactPinAnchors(BaseNodeViewer* view, ImVec2 origin,
                               float width, float headerHeight) const;

    bool widgetOpen() const;
    void drawInlineWidget(BaseNodeViewer* view, float width, float height) const;

    Vec2d drawTreeItem(BaseNodeViewer* view, double x, double y,

                       double width, double indent, bool standalone = false) const;

    void drawDetachedItems(BaseNodeViewer* view) const;

    void drawTreeRoot(BaseNodeViewer* view) const;

};

// Shared presentation predicates: used both when collecting connected pins
// (before node submission) and when painting their links (after submission).
bool insideOpenedFrame(const FrameNode* root, const FrameNode* node);
bool presentationInternalLinkAllowed(const FrameNode* first, const FrameNode* second,
                                     bool crossesSofaProxyBoundary = false);

struct FrameSignalLink {

    core::BaseInternalSignal* signal = nullptr;

    core::Allocator* listener = nullptr;

    ed::LinkId id;

    ed::PinId target;

};

// SOFA BaseLink endpoints are object accessors, not necessarily an input/output
// pair. Keep their logical direction separate from the concrete socket kinds.
struct FramePresentationLink {
    ed::LinkId id;
    FramePin* source = nullptr;
    FramePin* target = nullptr;
};

// A route aliases a persistent exported SOFA connectable to a public pin
// drawn on its last visible SofaNode. All pointers are transient/non-owning.
struct SofaVisualProxyRoute {
    const FrameNode* visibleNode = nullptr;
    BaseSocket* inputSocket = nullptr;
    BaseSocket* outputSocket = nullptr;
};

// Presentation-only routing resolution shared between the pre-draw visibility
// pass and FrameLink::draw, so both use the same folded-SOFA policy.
struct SofaResolvedLinkRoute {
    SofaVisualProxyRoute input;
    SofaVisualProxyRoute output;
    const FrameNode* visibleInput = nullptr;
    const FrameNode* visibleOutput = nullptr;
    bool crossesSofaProxyBoundary = false;
};

struct FrameLink {

    LinkGui* gui = nullptr;

    FramePin* input = nullptr;

    FramePin* output = nullptr;

    GraphDomain domain = GraphDomain::None;

    // Same routing policy for rendering and presentation consumers. No serialization here.
    void visitDrawRoute(const std::function<bool(BaseSocket*)>& wasDrawn,
                        const std::function<void(BaseSocket*, BaseSocket*, bool)>& emit) const;
    void draw(BaseNodeViewer* view) const;

};

/// Per-frame, non-owning resolved view of the Assist model.

/// GUI ownership remains in InternalData. This object only guarantees stable

/// lookup and traversal for the duration of one NodeView::draw call.

class EditorFrameGraph {
public:

    friend struct FrameNode;

    void build(core::ContainerContext* context, BaseNodeGui* focusedGui = nullptr);

    void collectLinks();

    void clear();

    BaseNodeGui* findGui(core::BaseNode* model) const;

    NodePinGui* findPin(core::InternalDataOwner* model) const;

    FrameNode* findNode(core::BaseNode* model) const;
    FrameNode* findNode(BaseNodeGui* gui) const;

    FramePin* findPin(NodePinGui* gui) const;

    FrameLink* findLink(LinkGui* gui) const;

    void registerSofaVisualProxy(core::BaseConnectable* real,
                                 FramePin* proxy, FrameNode* visibleNode,
                                 FramePin* displayedProxy = nullptr);
    SofaVisualProxyRoute sofaVisualProxyRoute(core::BaseConnectable* real) const;
    SofaResolvedLinkRoute resolveSofaLinkRoute(const FrameLink& link) const;
    bool hasVisibleConnections(const FrameNode* node) const {
        return m_connectedPresentationNodes.count(node) != 0;
    }
    void registerPresentationLink(const void* identity, std::size_t index,
                                  core::InternalDataOwner* source,
                                  core::InternalDataOwner* target);
    void drawPresentationLinks(BaseNodeViewer* view) const;
    std::size_t presentationLinkCount() const { return m_presentationLinks.size(); }
    std::size_t pendingPresentationLinkCount() const { return m_pendingPresentationLinks.size(); }

    static bool accepts(GraphProjection projection, GraphDomain domain);

    const std::vector<FrameNode*>& roots() const { return m_roots; }

    FrameNode* contextNode() const { return m_contextNode; }
    BaseNodeGui* focusedGui() const { return m_focusedGui; }
    // The opened SOFA context is a logical boundary; roots() are its children.
    const FrameNode* focusedFrame() const { return m_focusedFrame; }
    bool focusResolved() const { return m_focusResolved; }

    const std::vector<FrameNode*>& nodes(GraphProjection projection) const;

    const std::vector<FrameLink*>& links(GraphProjection projection) const;

    const std::unordered_set<LinkGui*>& links() const { return m_links; }

    void drawInternalSignalLinks(BaseNodeViewer* view) const;
    void captureRenderedPinGeometry();
    std::pair<bool, double> connectionOrderY(FramePin* pin) const;
    std::pair<bool, double> renderedPinY(FramePin* pin) const;
    std::pair<bool, double> connectionOrderY(BaseSocket* socket) const;
    std::pair<bool, double> renderedPinY(BaseSocket* socket) const;
    bool isSyntheticSignalPin(ed::PinId id) const;
    bool isSyntheticSignalLink(ed::LinkId id) const;

    // The initial pin is latched before rendering; do not expand unrelated
    // nodes during mouse-down, which would invalidate the source hit-test.
    void setConnectionGestureSource(ed::PinId source) { m_connectionGestureSource = source; }
    ed::PinId connectionGestureSource() const { return m_connectionGestureSource; }

private:

    FrameNode* addNode(core::BaseNode* node, FrameNode* parent, bool forceChildren = false);
    FramePin* addPin(core::InternalDataOwner* owner, FrameNode* node, GraphDomain domain, bool direct = true);
    void prepareDrawLists(FrameNode& node);
    void rebuildProjections();
    void collectInternalSignalLinks();
    void detectNodePositionChanges();
    void finalizeContextProxyPins(FrameNode& node);

    // Proxy ordering is cached per context and projection. It is recomputed
    // only after persistent node positions or the context's proxy topology
    // change, never because the viewport camera moved.
    struct ContextProxyOrder {
        std::weak_ptr<void> guiLifetime;
        std::uint64_t geometryRevision = 0;
        std::vector<const void*> inputs;
        std::vector<const void*> outputs;
    };
    struct NodePositionSnapshot {
        Vec2d position{0.0, 0.0};
        std::weak_ptr<void> guiLifetime;
    };
    std::array<std::unordered_map<BaseNodeGui*, NodePositionSnapshot>, 3> m_previousNodePositions;
    std::array<std::unordered_map<BaseNodeGui*, ContextProxyOrder>, 3> m_contextProxyOrders;
    std::array<std::uint64_t, 3> m_nodePositionRevision{{1, 1, 1}};
    std::array<std::uint64_t, 3> m_nodePositionGeometryRevision{{0, 0, 0}};

    std::deque<FrameNode> m_nodeStorage;
    std::deque<FramePin> m_pinStorage;
    std::deque<FrameLink> m_linkStorage;
    std::deque<FrameSignalLink> m_signalLinkStorage;
    struct PendingPresentationLink {
        const void* identity = nullptr;
        std::size_t index = 0;
        core::InternalDataOwner* source = nullptr;
        core::InternalDataOwner* target = nullptr;
    };
    std::vector<PendingPresentationLink> m_pendingPresentationLinks;
    std::vector<FramePresentationLink> m_presentationLinks;
    std::vector<FrameNode*> m_roots;
    FrameNode* m_contextNode = nullptr;
    // The opened SOFA node is a logical context boundary, not a rendered root.
    // Its *children* are the visible roots of the focused editor canvas.
    FrameNode* m_focusedFrame = nullptr;
    BaseNodeGui* m_focusedGui = nullptr; // Non-owning identity, never dereference during lookup
    bool m_focusResolved = false;
    ed::PinId m_connectionGestureSource = ed::PinId::Invalid; // presentation only
    std::vector<FrameNode*> m_mixedNodes;
    std::vector<FrameNode*> m_dataNodes;
    std::vector<FrameNode*> m_taskNodes;
    std::vector<FrameLink*> m_mixedLinks;
    std::vector<FrameLink*> m_dataLinks;
    std::vector<FrameLink*> m_taskLinks;

    // Per-frame indices provide O(1) resolution from persistent model/GUI
    // objects to their transient presentation records.
    std::unordered_map<core::BaseNode*, BaseNodeGui*> m_guiIndex;
    std::unordered_map<core::BaseNode*, FrameNode*> m_nodeIndex;
    std::unordered_map<BaseNodeGui*, FrameNode*> m_nodeGuiIndex;
    std::unordered_map<core::InternalDataOwner*, NodePinGui*> m_pinIndex;
    std::unordered_map<core::InternalDataOwner*, FramePin*> m_pinRecordIndex;
    std::unordered_map<NodePinGui*, FramePin*> m_pinGuiIndex;
    std::unordered_set<LinkGui*> m_links;
    // Resolved endpoints of visible cables, collected once before drawing.
    std::unordered_set<const FrameNode*> m_connectedPresentationNodes;
    std::unordered_map<LinkGui*, FrameLink*> m_linkIndex;
    std::unordered_map<core::BaseConnectable*, SofaVisualProxyRoute> m_sofaVisualProxyRoutes;
    // Exported proxy sockets have a different GUI from the SOFA data they
    // expose. A folded descendant can own their display without owning the
    // persistent model proxy.
    std::unordered_map<NodePinGui*, SofaVisualProxyRoute> m_sofaProxyVisualOwners;
    // Last complete rendered pin geometry.  Exact socket positions preserve the
    // visible row slots.  Semantic remote positions deliberately exclude the
    // short internal bridge of an exported proxy (both ends represent the same
    // connectable), otherwise child->proxy wiring would bias ordering toward the
    // child instead of the cable visible outside the block.  The connectable map
    // aliases a child socket with the external proxy socket used to draw its route;
    // this is essential for collapsed SOFA branches whose `externalInputs/Outputs`
    // contain child sockets while the visible link terminates on a proxy socket.
    std::array<std::unordered_map<std::uintptr_t, ImVec2>, 3> m_previousPinPosition;
    std::array<std::unordered_map<std::uintptr_t, ImVec2>, 3> m_previousRemotePinPosition;
    std::array<std::unordered_map<const core::BaseConnectable*, ImVec2>, 3> m_previousRemoteConnectablePosition;
    // Y sampled along the actual rendered curve at a fixed distance from each
    // endpoint. This is the primary ordering signal; endpoint geometry above is
    // retained as a robust fallback for backends/routes without a probe.
    std::array<std::unordered_map<std::uintptr_t, double>, 3> m_previousDepartureY;
    std::array<std::unordered_map<const core::BaseConnectable*, double>, 3> m_previousDepartureConnectableY;
};

} // namespace assist::visual
