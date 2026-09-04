#pragma once

#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace assist::core {
class BaseNode;
class ContainerContext;
class InternalDataOwner;
}

namespace assist::visual {

class BaseNodeGui;
class NodePinGui;
class BaseExternalNodePin;
class LinkGui;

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
};

struct FrameLink {
    LinkGui* gui = nullptr;
    FramePin* input = nullptr;
    FramePin* output = nullptr;
    GraphDomain domain = GraphDomain::None;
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

    static bool accepts(GraphProjection projection, GraphDomain domain);

    const std::vector<FrameNode*>& roots() const { return m_roots; }
    const std::vector<FrameNode*>& nodes(GraphProjection projection) const;
    const std::vector<FrameLink*>& links(GraphProjection projection) const;
    const std::unordered_set<LinkGui*>& links() const { return m_links; }

private:
    FrameNode* addNode(core::BaseNode* node, FrameNode* parent, bool forceChildren = false);
    FramePin* addPin(core::InternalDataOwner* owner, FrameNode* node, GraphDomain domain, bool direct = true);
    void addPins(FrameNode& node);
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
};

} // namespace assist::visual
