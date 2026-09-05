#pragma once

#include <node-editor.h>
#include <assist/core/type/Vec.h>

#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <memory>

namespace assist::core {
class BaseNode;
class ContainerContext;
class InternalDataOwner;
class BaseLocalTask;
class SignalContainer;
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
struct FrameNode;

class FrameNodeRenderer {
public:
    virtual ~FrameNodeRenderer() = default;
    virtual void draw(const FrameNode& node, BaseNodeViewer* view) = 0;
    virtual void renderWidget(const FrameNode&, int, BaseNodeViewer*) {}
};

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
    core::InternalDataOwner* model = nullptr;
    NodePinGui* gui = nullptr;
    BaseExternalNodePin* externalGui = nullptr;
    GraphDomain domain = GraphDomain::None;
    bool multiplexMember = false;
    bool multiplexEndpoint = false;
    FramePinLayout layout = FramePinLayout::None;
    std::string label;
    BaseSocket* inputSocket = nullptr;
    BaseSocket* outputSocket = nullptr;
    core::BaseLocalTask* task = nullptr;
    std::vector<FramePin*> taskInputs;
    std::vector<FramePin*> taskOutputs;
    float draw(BaseNodeViewer* view, unsigned width) const;
    static void drawSocket(BaseNodeViewer* view, BaseSocket* socket);
    static void drawSocketInsight(BaseSocket* socket);
    static void drawSignalInsight(core::SignalContainer* container);
    static void drawSocketMenu(BaseSocket* socket);
    static void socketDoubleClick(BaseSocket* socket);
    static void drawSocketIcon(const BaseSocket& socket);
    static void drawExportedSocket(BaseSocket* socket, ed::PinKind kind);
    static void drawExternalIcon(BaseExternalNodePin* pin);
    static void drawExternalInsight(BaseExternalNodePin* pin);
    static void drawExternalMenu(BaseExternalNodePin* pin);
    static void drawExternalTooltip(BaseNodeViewer* view, BaseExternalNodePin* pin);
    static double drawList(BaseNodeViewer* view, const std::vector<FramePin*>& pins, float width);
    float drawGrouped(BaseNodeViewer* view, float width, bool input) const;
    void drawExpanded(BaseNodeViewer* view, float x, float y) const;
    void collectLinks(std::unordered_set<LinkGui*>& links) const;
};

struct FrameNode {
    core::BaseNode* model = nullptr;
    BaseNodeGui* gui = nullptr;
    FrameNode* parent = nullptr;
    GraphDomain domain = GraphDomain::None;
    std::vector<FrameNode*> children;
    std::vector<FramePin*> pins;
    std::vector<FramePin*> directPins;
    std::vector<FramePin*> contextInputs;
    std::vector<FramePin*> contextOutputs;
    std::vector<FramePin*> inoutPins;
    std::vector<FramePin*> inputPins;
    std::vector<FramePin*> outputPins;
    std::vector<FramePin*> taskPins;
    std::vector<FramePin*> headerPins;
    std::shared_ptr<FrameNodeRenderer> renderer;
    BaseWidget* widget = nullptr;

    static float drawHeaderText(float width, const char* name, const char* subtitle = nullptr,
                                BaseNodeGui* state = nullptr);

    void draw(BaseNodeViewer* view) const;
    void renderWidget(int tabsY, BaseNodeViewer* view) const;
    void collectLinks(std::unordered_set<LinkGui*>& links) const;
    double drawPins(BaseNodeViewer* view, bool tasks) const;
    double drawDataAndExportedPins(BaseNodeViewer* view) const;
    void drawChildren(BaseNodeViewer* view, Vec2d offset) const;
    void drawExportedPins(BaseNodeViewer* view) const;
    void drawBoundaryIcons(BaseNodeViewer* view, ImVec2 position, bool inputs) const;
    void drawBoundaryAnchors(ImVec2 position, bool inputs) const;
};

struct FrameLink {
    LinkGui* gui = nullptr;
    FramePin* input = nullptr;
    FramePin* output = nullptr;
    GraphDomain domain = GraphDomain::None;

    void draw(NodeView* view) const;
};

/// Per-frame, non-owning resolved view of the Assist model.
/// GUI ownership remains in InternalData. This object only guarantees stable
/// lookup and traversal for the duration of one NodeView::draw call.
class EditorFrameGraph {
public:
    void build(core::ContainerContext* context);
    void collectLinks();
    void clear();

    BaseNodeGui* findGui(core::BaseNode* model) const;
    NodePinGui* findPin(core::InternalDataOwner* model) const;
    FrameNode* findNode(core::BaseNode* model) const;
    FramePin* findPin(NodePinGui* gui) const;
    FrameLink* findLink(LinkGui* gui) const;

    static bool accepts(GraphProjection projection, GraphDomain domain);

    const std::vector<FrameNode*>& roots() const { return m_roots; }
    FrameNode* contextNode() const { return m_contextNode; }
    const std::vector<FrameNode*>& nodes(GraphProjection projection) const;
    const std::vector<FrameLink*>& links(GraphProjection projection) const;
    const std::unordered_set<LinkGui*>& links() const { return m_links; }

private:
    FrameNode* addNode(core::BaseNode* node, FrameNode* parent, bool forceChildren = false);
    FramePin* addPin(core::InternalDataOwner* owner, FrameNode* node, GraphDomain domain, bool direct = true);
    void addPins(FrameNode& node);
    void prepareDrawLists(FrameNode& node);
    void rebuildProjections();

    std::vector<FrameNode> m_nodeStorage;
    std::vector<FramePin> m_pinStorage;
    std::vector<FrameLink> m_linkStorage;
    std::vector<FrameNode*> m_roots;
    FrameNode* m_contextNode = nullptr;
    std::vector<FrameNode*> m_mixedNodes;
    std::vector<FrameNode*> m_dataNodes;
    std::vector<FrameNode*> m_taskNodes;
    std::vector<FrameLink*> m_mixedLinks;
    std::vector<FrameLink*> m_dataLinks;
    std::vector<FrameLink*> m_taskLinks;
    std::unordered_map<core::BaseNode*, BaseNodeGui*> m_guiIndex;
    std::unordered_map<core::BaseNode*, FrameNode*> m_nodeIndex;
    std::unordered_map<BaseNodeGui*, FrameNode*> m_nodeGuiIndex;
    std::unordered_map<core::InternalDataOwner*, NodePinGui*> m_pinIndex;
    std::unordered_map<core::InternalDataOwner*, FramePin*> m_pinRecordIndex;
    std::unordered_map<NodePinGui*, FramePin*> m_pinGuiIndex;
    std::unordered_set<LinkGui*> m_links;
    std::unordered_map<LinkGui*, FrameLink*> m_linkIndex;
};

} // namespace assist::visual
