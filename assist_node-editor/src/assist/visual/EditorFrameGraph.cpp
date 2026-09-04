#include <assist/visual/EditorFrameGraph.h>

#include <assist/core/model/Context.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/ProxyLink.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/drawing/Links.h>
#include <assist/visual/drawing/Socket.h>
#include <functional>

namespace assist::visual {
namespace {

GraphDomain classifyNode(core::BaseNode* node) {
    GraphDomain domain = GraphDomain::None;
    if (dynamic_cast<core::BaseDataNode*>(node))
        domain |= GraphDomain::Data;
    if (dynamic_cast<core::TaskNode*>(node))
        domain |= GraphDomain::Task;
    if (dynamic_cast<core::BaseNodeContext*>(node))
        domain |= GraphDomain::Container;

    return domain;
}

GraphDomain classifyPin(core::InternalDataOwner* owner) {
    if (dynamic_cast<core::BaseLocalTask*>(owner) ||
        dynamic_cast<core::TaskInput_BaseConnectable*>(owner) ||
        dynamic_cast<core::BaseSignalOut*>(owner) ||
        dynamic_cast<core::BaseMultiplexorSignalInputAccessor*>(owner) ||
        dynamic_cast<core::BaseMultiplexorSignalOutputAccessor*>(owner))
        return GraphDomain::Task;
    if (auto* proxy = dynamic_cast<core::BaseProxy*>(owner))
        return classifyPin(proxy->getConnectable());
    return GraphDomain::Data;
}

template<class Iterable>
std::size_t iterableSize(Iterable&& iterable) {
    std::size_t result = 0;
    for ([[maybe_unused]] auto* value : iterable)
        ++result;
    return result;
}

} // namespace

void EditorFrameGraph::clear() {
    m_links.clear();
    m_pinIndex.clear();
    m_pinRecordIndex.clear();
    m_pinGuiIndex.clear();
    m_guiIndex.clear();
    m_nodeIndex.clear();
    m_nodeGuiIndex.clear();
    m_roots.clear();
    m_contextNode = nullptr;
    m_mixedNodes.clear();
    m_dataNodes.clear();
    m_taskNodes.clear();
    m_mixedLinks.clear();
    m_dataLinks.clear();
    m_taskLinks.clear();
    m_linkStorage.clear();
    m_pinStorage.clear();
    m_nodeStorage.clear();
}

void EditorFrameGraph::build(core::ContainerContext* context) {
    clear();
    if (!context)
        return;

    // Pointer stability is required because FrameNode stores child pointers.
    // Reserve the complete subtree before inserting any record.
    std::size_t nodeCount = 0;
    std::size_t pinCount = 0;
    std::function<void(core::BaseNode*, bool)> countNode = [&](core::BaseNode* node, bool forceChildren) {
        ++nodeCount;
        pinCount += iterableSize(node->getParams());
        if (dynamic_cast<core::BaseDataNode*>(node))
            ++pinCount;
        if (auto* links = dynamic_cast<core::BaseLinkContainer*>(node))
            pinCount += iterableSize(links->getLinks()) + iterableSize(links->getDataIn()) + iterableSize(links->getDataOut());
        if (auto* tasks = dynamic_cast<core::TaskContainer*>(node)) {
            for (auto* task : tasks->getTasks()) {
                ++pinCount;
                for (auto* input : task->get_inputs())
                    if (dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                        ++pinCount;
                pinCount += iterableSize(task->getOutputSignals());
            }
        }
        if (auto* child = dynamic_cast<core::BaseNodeContext*>(node)) {
            pinCount += iterableSize(child->inputProxies()) + iterableSize(child->inputMultiplex());
            pinCount += iterableSize(child->outputProxies()) + iterableSize(child->outputMultiplex());
            BaseNodeGui* gui = NodeEditor::toGui(node);
            auto* expandable = dynamic_cast<ExpandableNodeGui*>(gui);
            if (forceChildren || (expandable && expandable->isExpanded()))
                for (auto* nested : child->getNodes())
                    countNode(nested, false);
        }
    };
    if (auto* contextNode = dynamic_cast<core::BaseNode*>(context))
        countNode(contextNode, true);
    else
        for (auto* node : context->getNodes()) countNode(node, false);
    m_nodeStorage.reserve(nodeCount);
    m_pinStorage.reserve(pinCount);

    if (auto* contextNode = dynamic_cast<core::BaseNode*>(context)) {
        if (auto* contextRecord = addNode(contextNode, nullptr, true)) {
            m_contextNode = contextRecord;
            m_roots = contextRecord->children;
        }
    } else {
        for (auto* node : context->getNodes()) {
            if (auto* frameNode = addNode(node, nullptr))
                m_roots.push_back(frameNode);
        }
    }
    rebuildProjections();
}

FrameNode* EditorFrameGraph::addNode(core::BaseNode* node, FrameNode* parent, bool forceChildren) {
    if (!node)
        return nullptr;

    BaseNodeGui* gui = NodeEditor::toGui(node);
    if (!gui)
        return nullptr;
    if (auto found = m_nodeGuiIndex.find(gui); found != m_nodeGuiIndex.end())
        return found->second;

    m_nodeStorage.push_back({});
    FrameNode& frameNode = m_nodeStorage.back();
    frameNode.model = node;
    frameNode.gui = gui;
    frameNode.parent = parent;
    frameNode.domain = classifyNode(node);
    m_guiIndex.emplace(node, gui);
    m_nodeIndex.emplace(node, &frameNode);
    m_nodeGuiIndex.emplace(gui, &frameNode);

    addPins(frameNode);

    if (frameNode.domain == GraphDomain::None)
        frameNode.domain = GraphDomain::Data | GraphDomain::Task;

    if (auto* childContext = dynamic_cast<core::BaseNodeContext*>(node)) {
        auto* expandable = dynamic_cast<ExpandableNodeGui*>(gui);
        if (forceChildren || (expandable && expandable->isExpanded()))
            for (auto* child : childContext->getNodes())
                if (auto* childRecord = addNode(child, &frameNode))
                    frameNode.children.push_back(childRecord);
    }
    return &frameNode;
}

FramePin* EditorFrameGraph::addPin(core::InternalDataOwner* owner, FrameNode* node, GraphDomain domain, bool direct) {
    if (!owner)
        return nullptr;
    if (auto found = m_pinRecordIndex.find(owner); found != m_pinRecordIndex.end())
        return found->second;

    NodePinGui* gui = NodeEditor::toPinGui(owner);
    if (!gui)
        return nullptr;
    if (auto found = m_pinGuiIndex.find(gui); found != m_pinGuiIndex.end())
        return found->second;

    bool multiplexMember = false;
    if (auto* proxy = dynamic_cast<core::BaseProxy*>(owner))
        multiplexMember = proxy->isMultiplex();
    auto* externalGui = dynamic_cast<BaseExternalNodePin*>(gui);
    bool multiplexEndpoint = dynamic_cast<core::BaseMultiplexProxy*>(owner) != nullptr;
    m_pinStorage.push_back({owner, gui, externalGui, domain, multiplexMember, multiplexEndpoint});
    FramePin* result = &m_pinStorage.back();
    m_pinIndex.emplace(owner, gui);
    m_pinRecordIndex.emplace(owner, result);
    m_pinGuiIndex.emplace(gui, result);
    if (node)
        node->pins.push_back(result);
    if (node && direct)
        node->directPins.push_back(result);
    if (node)
        node->domain |= domain;
    return result;
}

void EditorFrameGraph::addPins(FrameNode& node) {
    auto* model = node.model;
    for (auto* parameter : model->getParams())
        addPin(parameter->toConnectable(), &node, GraphDomain::Data);

    // Data nodes are themselves connectables and are rendered as a pin by
    // DataNodeGui in addition to any parameters they own.
    if (auto* data = dynamic_cast<core::BaseDataNode*>(model))
        addPin(data, &node, GraphDomain::Data);

    if (auto* links = dynamic_cast<core::BaseLinkContainer*>(model)) {
        for (auto* pin : links->getLinks()) addPin(pin, &node, GraphDomain::Data);
        for (auto* pin : links->getDataIn()) addPin(pin, &node, GraphDomain::Data);
        for (auto* pin : links->getDataOut()) addPin(pin, &node, GraphDomain::Data);
    }
    if (auto* tasks = dynamic_cast<core::TaskContainer*>(model)) {
        for (auto* task : tasks->getTasks()) {
            addPin(task, &node, GraphDomain::Task);
            for (auto* input : task->get_inputs())
                if (auto* connectable = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                    addPin(connectable, &node, GraphDomain::Task, false);
            for (auto* output : task->getOutputSignals())
                addPin(output, &node, GraphDomain::Task, false);
        }
    }

    if (auto* context = dynamic_cast<core::BaseNodeContext*>(model)) {
        for (auto* pin : context->inputProxies())
            if (auto* record = addPin(pin, &node, classifyPin(pin), false)) node.contextInputs.push_back(record);
        for (auto* pin : context->inputMultiplex())
            if (auto* record = addPin(pin, &node, classifyPin(pin), false)) node.contextInputs.push_back(record);
        for (auto* pin : context->outputProxies())
            if (auto* record = addPin(pin, &node, classifyPin(pin), false)) node.contextOutputs.push_back(record);
        for (auto* pin : context->outputMultiplex())
            if (auto* record = addPin(pin, &node, classifyPin(pin), false)) node.contextOutputs.push_back(record);
    }
}

void EditorFrameGraph::collectLinks() {
    m_links.clear();
    m_linkStorage.clear();
    m_mixedLinks.clear();
    m_dataLinks.clear();
    m_taskLinks.clear();
    for (FrameNode* node : m_roots)
        node->gui->get_links(m_links);

    // The current context itself is not drawn as a node. Collect only its own
    // interface pins; traversing get_links() here would visit every root twice.
    if (m_contextNode) {
        for (FramePin* pin : m_contextNode->directPins) pin->gui->get_links(m_links);
        for (FramePin* pin : m_contextNode->contextInputs) pin->gui->get_links(m_links);
        for (FramePin* pin : m_contextNode->contextOutputs) pin->gui->get_links(m_links);
    }

    m_linkStorage.reserve(m_links.size());
    for (LinkGui* gui : m_links) {
        FramePin* input = nullptr;
        FramePin* output = nullptr;
        if (gui->getInputSocket()) {
            auto found = m_pinGuiIndex.find(gui->getInputSocket()->get_pin());
            if (found != m_pinGuiIndex.end()) input = found->second;
        }
        if (gui->getOutputSocket()) {
            auto found = m_pinGuiIndex.find(gui->getOutputSocket()->get_pin());
            if (found != m_pinGuiIndex.end()) output = found->second;
        }

        GraphDomain domain = GraphDomain::Data;
        if ((input && hasDomain(input->domain, GraphDomain::Task)) ||
            (output && hasDomain(output->domain, GraphDomain::Task)))
            domain = GraphDomain::Task;

        m_linkStorage.push_back({gui, input, output, domain});
    }

    for (FrameLink& link : m_linkStorage) {
        m_mixedLinks.push_back(&link);
        if (hasDomain(link.domain, GraphDomain::Data)) m_dataLinks.push_back(&link);
        if (hasDomain(link.domain, GraphDomain::Task)) m_taskLinks.push_back(&link);
    }
}

void EditorFrameGraph::rebuildProjections() {
    for (FrameNode& node : m_nodeStorage) {
        FrameNode* record = &node;
        m_mixedNodes.push_back(record);
        if (hasDomain(node.domain, GraphDomain::Data) || hasDomain(node.domain, GraphDomain::Container))
            m_dataNodes.push_back(record);
        if (hasDomain(node.domain, GraphDomain::Task) || hasDomain(node.domain, GraphDomain::Container))
            m_taskNodes.push_back(record);
    }
}

const std::vector<FrameNode*>& EditorFrameGraph::nodes(GraphProjection projection) const {
    switch (projection) {
    case GraphProjection::DataFlow: return m_dataNodes;
    case GraphProjection::TaskFlow: return m_taskNodes;
    case GraphProjection::Mixed: return m_mixedNodes;
    }
    return m_mixedNodes;
}

const std::vector<FrameLink*>& EditorFrameGraph::links(GraphProjection projection) const {
    switch (projection) {
    case GraphProjection::DataFlow: return m_dataLinks;
    case GraphProjection::TaskFlow: return m_taskLinks;
    case GraphProjection::Mixed: return m_mixedLinks;
    }
    return m_mixedLinks;
}

BaseNodeGui* EditorFrameGraph::findGui(core::BaseNode* model) const {
    auto found = m_guiIndex.find(model);
    return found == m_guiIndex.end() ? nullptr : found->second;
}

NodePinGui* EditorFrameGraph::findPin(core::InternalDataOwner* model) const {
    auto found = m_pinIndex.find(model);
    return found == m_pinIndex.end() ? nullptr : found->second;
}

FrameNode* EditorFrameGraph::findNode(core::BaseNode* model) const {
    auto found = m_nodeIndex.find(model);
    return found == m_nodeIndex.end() ? nullptr : found->second;
}

FramePin* EditorFrameGraph::findPin(NodePinGui* gui) const {
    auto found = m_pinGuiIndex.find(gui);
    return found == m_pinGuiIndex.end() ? nullptr : found->second;
}

bool EditorFrameGraph::accepts(GraphProjection projection, GraphDomain domain) {
    switch (projection) {
    case GraphProjection::Mixed: return true;
    case GraphProjection::DataFlow:
        return hasDomain(domain, GraphDomain::Data) || hasDomain(domain, GraphDomain::Container);
    case GraphProjection::TaskFlow:
        return hasDomain(domain, GraphDomain::Task) || hasDomain(domain, GraphDomain::Container);
    }
    return true;
}

} // namespace assist::visual
