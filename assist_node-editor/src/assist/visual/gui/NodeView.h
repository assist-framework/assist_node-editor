#pragma once

#include <node-editor.h>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <cassert>
#include <iostream>
#include <array>
#include <chrono>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
#include <unordered_set>

#include <assist/core/ObjectFactory.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/model/Context.h>
#include <assist/visual/DataViewReference.h>
#include <assist/visual/HoverDelay.h>
#include <assist/core/model/links/ProxyLink.h>
#include <assist/core/model/nodes/GroupNode.h>
#include <assist/core/ObjectFactory.h>

#include <assist/visual/drawing/BaseNodeGui.h>

#include <assist/visual/window/ImguiWindow.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/Utils.h>
#include <assist/visual/MenuNodeView.h>

#include <assist/visual/custom_gui/CustomGUI/NamespaceMapEntries.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/EditorFrameGraph.h>
#include <assist/visual/drawing/Links.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/drawing/ResizeAreaGui.h>
#include <assist/visual/inspector/DataInspector.h>
#include <assist/visual/widget/WidgetFactory.h>

#include <assist/visual/NodeEditor.h>

namespace assist::visual {

// Per-editor popup policy. A sketch can provide metadata-only actions without
// changing the menus used by normal runtime NodeView instances.
class NodeContextMenuFactory {
public:
    virtual ~NodeContextMenuFactory() = default;
    virtual void drawContextMenu(core::ContainerContext* context, const ImVec2& position) = 0;
    virtual void drawNodeMenu(core::BaseNode* node) = 0;
    virtual bool drawPinMenu(core::BaseNode*, const FramePin&, bool) { return false; }
    virtual void drawTaskMenu(core::BaseNode*, const std::string&) {}
};

// The destination must be resolved before mutating a context's node collection.
namespace detail {
inline core::BaseNode::SPtr commitCreatedNode(core::BaseNode::SPtr node,
                                              core::ContainerContext* destination,
                                              const Vec2d& position,
                                              bool initialize = true) {
    if (!node || !destination) return nullptr;
    destination->moveNode(node);
    if (node->getContainerContext() != destination) {
        std::cerr << "[NodeEditor] Cannot add component '"
                  << node->getClassName() << "' to the selected context.\n";
        return nullptr;
    }
    if (initialize) node->init();
    if (auto* gui = NodeEditor::toGui(node.get()))
        gui->setPosition(position);
    return node;
}
// ClassEntry pointers are stable for the lifetime of a registered factory.
// Queue the selection from ImGui; mutate the model on the following frame.
struct PendingNodeCreation {
    core::ClassEntry* entry = nullptr;
    core::ContainerContext* context = nullptr;
    ImVec2 position{0.0f, 0.0f};
    void queue(core::ClassEntry* e, core::ContainerContext* c, ImVec2 p) {
        entry = e; context = c; position = p;
    }
    bool pending() const { return entry != nullptr; }
};

struct PendingGroupCreation {
    struct NodePosition {
        core::BaseNode* node = nullptr;
        Vec2d absolute{0.0, 0.0};
    };
    core::ContainerContext* context = nullptr;
    std::vector<NodePosition> nodes;
    bool pending() const { return context && nodes.size() > 1; }
};
} // namespace detail

// Independent editor pin identity which forwards all model operations to the
// original Data socket. The alias is a presentation object, not an extra Data
// or an extra model connection.
class DataViewSocket final : public BaseSocket {
public:
    DataViewSocket(BaseSocket* original, core::ContainerContext* context)
        : BaseSocket(original ? original->get_pin() : nullptr)
        , m_original(original), m_context(context) {}

    void rebind(BaseSocket* original, core::ContainerContext* context) {
        m_original = original;
        m_pin = original ? original->get_pin() : nullptr;
        m_context = context;
    }
    BaseSocket* realSocket() override {
        return m_original ? m_original->realSocket() : nullptr;
    }
    SocketIconKind iconKind() const override {
        return m_original ? m_original->iconKind() : SocketIconKind::Diamond;
    }
    const std::type_info& getSocketTypeInfo() const override {
        return m_original ? m_original->getSocketTypeInfo() : typeid(void);
    }
    SocketType type() const override {
        return m_original ? m_original->type() : INPUT;
    }
    unsigned getNbEvent() override {
        return m_original ? m_original->getNbEvent() : 0;
    }
    core::BaseConnectable* getConnectable() override {
        return m_original ? m_original->getConnectable() : nullptr;
    }
    core::ContainerContext* getContainerContext() override {
        return m_context;
    }
    bool canConnect(BaseSocket* peer, std::stringstream* err) override {
        auto* actual = realSocket();
        auto* other = peer ? peer->realSocket() : nullptr;
        return actual && other && actual->canConnect(other, err);
    }
    void connect(BaseSocket* peer) override {
        auto* actual = realSocket();
        auto* other = peer ? peer->realSocket() : nullptr;
        if (actual && other) actual->connect(other);
    }
    void disconnect(BaseSocket* peer) override {
        auto* actual = realSocket();
        auto* other = peer ? peer->realSocket() : nullptr;
        if (actual && other) actual->disconnect(other);
    }
    void update_links() override {} // Links belong to the original Data.

private:
    BaseSocket* m_original = nullptr; // refreshed before each editor frame
    core::ContainerContext* m_context = nullptr;
};

// View-only state used to feed Data Views through the exact same node/widget
// renderer as ordinary DataNodes. It is deliberately not attached to the
// model's InternalData: its geometry only belongs to NodeView's .view state.
class DataViewNodeGui final : public BaseNodeGui {
public:
    DataViewNodeGui(core::BaseData* source, core::ContainerContext* context)
        : m_source(source), m_context(context), m_resize(this) {}

    void rebind(core::BaseData* source, core::ContainerContext* context) {
        m_source = source;
        m_context = context;
    }

    void drawResize(BaseNodeViewer* view) {
        m_resize.draw_resize(view->get_resizePadding());
    }

    void get_links(std::unordered_set<LinkGui*>&) override {}
    const char* getName() const override {
        return m_source ? m_source->getName() : "Disconnected Data View";
    }
    const std::type_info& getOwnerType() override {
        return m_source ? typeid(*m_source) : typeid(DataViewNodeGui);
    }
    core::BaseNode::SPtr duplicate(BaseNodeViewer*) override { return nullptr; }
    Iterable<BaseSocket> input_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }
    Iterable<BaseSocket> output_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }
    core::ContainerContext* getContext() const override { return m_context; }
    core::InternalDataOwner* inspectorOwner() const override { return m_source; }
    void menuAction(BaseNodeViewer*) override {}
    void drawTreeMenu(BaseNodeViewer*) override {}
    void deleteNode() override {}
    void doubleClickAction(BaseNodeViewer*) override {
        if (m_source) visual::open_data_inspector_popup(m_source);
    }

    void resizeAction(BaseNodeViewer*) override {
        const ImVec2 canvas = ed::GetNodePosition(getId());
        Vec2d& position = p_position.beginEdit();
        Vec2d& size = p_size.beginEdit();
        const ImVec2 mouse = ed::ScreenToCanvas(ImGui::GetMousePos());
        const Vec2d minimum = m_header_size;

        if (m_resize.m_resizing[0]) {
            const double delta = std::min<double>(mouse.x - canvas.x,
                                                  size[0] - minimum[0]);
            size[0] -= delta;
            position[0] += delta;
        }
        if (m_resize.m_resizing[1]) {
            const double delta = std::min<double>(mouse.y - canvas.y,
                                                  size[1] - minimum[1]);
            size[1] -= delta;
            position[1] += delta;
        }
        if (m_resize.m_resizing[2])
            size[0] = std::max<double>(minimum[0], mouse.x - canvas.x);
        if (m_resize.m_resizing[3])
            size[1] = std::max<double>(minimum[1], mouse.y - canvas.y);

        p_position.endEdit();
        p_size.endEdit();
    }

private:
    core::BaseData* m_source = nullptr;
    core::ContainerContext* m_context = nullptr;
    ResizeAreaGui m_resize;
};

// Presentation aliases reuse the real input/output sockets when available.
class DataViewOutputPin final : public NodePinGui, public InputPin, public OutputPin {
public:
    void rebind(DataViewSocket* input, DataViewSocket* output) {
        m_input = input;
        m_socket = output;
    }
    PinType getPinType() override {
        return m_input ? (m_socket ? PIN_INOUT : PIN_INPUT) : PIN_OUTPUT;
    }
    bool isVisible() const override {
        return (m_socket && m_socket->isVisible()) || (m_input && m_input->isVisible());
    }
    void setVisible(bool visible) override {
        if (m_input) m_input->setVisibility(visible);
        if (m_socket) m_socket->setVisibility(visible);
    }
    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::InOutLabel;
        frame.label = "value";
        frame.inputSocket = m_input;
        frame.outputSocket = m_socket;
    }
    void get_links(std::unordered_set<LinkGui*>&) override {}
    BaseSocket* getInSocket() override { return m_input; }
    BaseSocket* getOutSocket() override { return m_socket; }
    Iterable<BaseSocket> input_sockets() override {
        if (m_input) return core::makeSingleIterable<BaseSocket>(m_input);
        return core::makeEmptyIterable<BaseSocket>();
    }
    Iterable<BaseSocket> output_sockets() override {
        if (m_socket) return core::makeSingleIterable<BaseSocket>(m_socket);
        return core::makeEmptyIterable<BaseSocket>();
    }
    const char* getName() const override { return "value"; }

private:
    DataViewSocket* m_input = nullptr;
    DataViewSocket* m_socket = nullptr;
};

class NodeView : public BaseCustomGUI, public BaseNodeViewer {
    friend class MenuNodeView;

public:

    void beginDrawFrame() override { m_drawnNodeIds.clear(); m_drawnPinIds.clear(); m_drawnLinkIds.clear(); }
    bool registerNodeId(ed::NodeId id) override { return m_drawnNodeIds.insert(id.Get()).second; }
    bool registerPinId(ed::PinId id) override { return m_drawnPinIds.insert(id.Get()).second; }
    bool registerLinkId(ed::LinkId id) override { return m_drawnLinkIds.insert(id.Get()).second; }
    bool hasDrawnPin(ed::PinId id) const override {
        return id && m_drawnPinIds.count(id.Get()) != 0;
    }

    // Optional runtime diagnostics for reproducible Python-driven rendering tests.
    // A submitted link is not necessarily accepted by the node-editor backend:
    // ed::Link() rejects links whose pins were not submitted in this frame.
    struct FrameRenderStats {
        std::uint64_t frame = 0;
        std::size_t modelLinks = 0;
        std::size_t submittedNodes = 0;
        std::size_t submittedPins = 0;
        std::size_t submittedLinks = 0;
        std::size_t activeModelLinks = 0;
        std::size_t culledRootNodes = 0;
        std::size_t selectedObjects = 0;
        std::size_t acceptedLinks = 0;
        std::size_t oneEndpointOutside = 0;
        std::size_t bothEndpointsOutside = 0;
        float zoom = 1.0f;
        std::vector<std::uintptr_t> acceptedLinkIds;
        std::size_t sofaProxyModelLinks = 0;
        std::size_t sofaProxyAcceptedLinks = 0;
        std::size_t sofaBoundaryModelLinks = 0;
        std::size_t sofaBoundaryAcceptedLinks = 0;
    };

    void enableFrameDiagnostics(bool enabled) { m_frameDiagnosticsEnabled = enabled; }
    FrameRenderStats frameRenderStats() const { return m_frameRenderStats; }
    std::array<float, 4> canvasViewBounds() const {
        if (!m_Editor) return {0.f, 0.f, 0.f, 0.f};
        const ImRect& r = m_Editor->GetViewRect();
        return {r.Min.x, r.Min.y, r.Max.x, r.Max.y};
    }
    void navigateToCanvasBounds(const ImRect& bounds) {
        if (!m_Editor) return;
        ed::SetCurrentEditor(m_Editor);
        m_Editor->NavigateTo(bounds, true, 0.0f);
    }

    struct DataViewPresentation {
        DataViewReference source;
        core::ContainerContext* context = nullptr;
        std::string sourcePathNode;
        std::string sourcePathAttribute;
        Vec2d position{0.0, 0.0};
        bool selected = false;
        std::unique_ptr<DataViewNodeGui> gui;
        DataViewOutputPin outputPin;
        std::unique_ptr<DataViewSocket> inputSocket;
        std::unique_ptr<DataViewSocket> outputSocket;
        // A view can choose a local cable route without changing the model.
        std::unordered_map<core::BaseConnectable*, std::unique_ptr<DataViewPeerReference>> preferredInputPeers;
        std::unordered_map<core::BaseConnectable*, std::unique_ptr<DataViewPeerReference>> preferredOutputPeers;
    };
    using DataViewPresentationPtr = std::shared_ptr<DataViewPresentation>;

    const std::vector<DataViewPresentationPtr>& getDataViews() const {
        return m_dataViews;
    }
    bool isDataViewContextAlive(core::ContainerContext* context) const {
        return contextIsAlive(context);
    }
    void clearDataViews() {
        m_dataViewFrames.clear();
        m_dataViews.clear();
    }

    // SOFA BaseData wrappers, ASSIST DataOut/DataInOut and DataNode all share
    // the Core connectable interface. Do not special-case SOFA or templates.
    static core::BaseConnectable* dataViewEndpoint(core::BaseData* source) {
        if (!source) return nullptr;
        auto* endpoint = dynamic_cast<core::BaseConnectable*>(source);
        if (!endpoint)
            if (auto* param = dynamic_cast<core::BaseParams*>(source))
                endpoint = param->toConnectable();
        for (unsigned depth = 0; endpoint && depth < 32; ++depth) {
            auto* proxy = dynamic_cast<core::BaseProxy*>(endpoint);
            if (!proxy) break;
            auto* next = proxy->getConnectable();
            if (!next || next == endpoint) return nullptr;
            endpoint = next;
        }
        return endpoint;
    }

    static core::BaseConnectable* dataViewRealEndpoint(core::BaseConnectable* endpoint) {
        for (unsigned depth = 0; endpoint && depth < 32; ++depth) {
            auto* proxy = dynamic_cast<core::BaseProxy*>(endpoint);
            if (!proxy) break;
            auto* next = proxy->getConnectable();
            if (!next || next == endpoint) return nullptr;
            endpoint = next;
        }
        return endpoint;
    }

    static bool dataViewSocketsShareEndpoint(BaseSocket* first, BaseSocket* second) {
        auto* left = first ? first->realSocket() : nullptr;
        auto* right = second ? second->realSocket() : nullptr;
        if (!left || !right) return false;
        if (left == right) return true;
        auto* leftEndpoint = dataViewRealEndpoint(left->getConnectable());
        auto* rightEndpoint = dataViewRealEndpoint(right->getConnectable());
        return leftEndpoint && leftEndpoint == rightEndpoint;
    }

    // Locate the source-side boundary below the common ancestor. This is used
    // only to find an export that already belongs to a real model connection
    // (or to read an older .view); presenting a DataView never creates it.
    static core::ContainerContext* dataViewSourceContext(core::BaseData* source) {
        auto* endpoint = dataViewEndpoint(source);
        auto* owner = endpoint ? endpoint->getConnectableOwner() : nullptr;
        return owner ? owner->getContainerContext() : nullptr;
    }

    // Last source boundary before the common ancestor. Never traverse
    // past the ancestor itself when the source already belongs to it.
    static core::BaseNodeContext* dataViewReferenceBoundary(
        core::ContainerContext* original, core::ContainerContext* destination) {
        if (!original || !destination) return nullptr;
        auto* common = core::ContainerContext::findLCA(original, destination);
        if (!common || original == common) return nullptr;
        auto* cursor = original;
        while (cursor && cursor->getParent() != common)
            cursor = cursor->getParent();
        return dynamic_cast<core::BaseNodeContext*>(cursor);
    }

    static bool refreshDataViewSockets(DataViewPresentation& entry) {
        auto* endpoint = dataViewEndpoint(entry.source.source());
        auto* gui = endpoint ? NodeEditor::toPinGui(
            dynamic_cast<core::InternalDataOwner*>(endpoint)) : nullptr;
        BaseSocket* input = nullptr;
        BaseSocket* output = nullptr;
        if (gui) {
            for (auto* socket : gui->input_sockets())
                if (!input && socket) input = socket;
            for (auto* socket : gui->output_sockets())
                if (!output && socket) output = socket;
        }
        auto update = [&entry](std::unique_ptr<DataViewSocket>& alias,
                                BaseSocket* original) {
            if (!original) { alias.reset(); return; }
            if (!alias) alias = std::make_unique<DataViewSocket>(original, entry.context);
            else alias->rebind(original, entry.context);
            alias->setVisibility(true);
        };
        // Only alias real capabilities; actual wires use original sockets.
        update(entry.inputSocket, input);
        update(entry.outputSocket, output);
        entry.outputPin.rebind(entry.inputSocket.get(), entry.outputSocket.get());
        // Widget-only Data Views remain useful for non-connectable/read-only
        // Data. A connectable output is added whenever the source provides one.
        return entry.source.connected();
    }

    DataViewPresentationPtr addDataView(core::BaseData* source,
                                        core::ContainerContext* context,
                                        const Vec2d& position,
                                        std::string pathNode = {},
                                        std::string pathAttribute = {},
                                        const Vec2d& size = Vec2d{0.0, 0.0}) {
        if (!context) context = dataViewSourceContext(source);
        if (!context || !contextIsAlive(context)) return nullptr;
        auto entry = std::make_shared<DataViewPresentation>();
        entry->context = context;
        entry->position = position;
        entry->sourcePathNode = std::move(pathNode);
        entry->sourcePathAttribute = std::move(pathAttribute);
        if (source && !entry->source.bind(source)) return nullptr;
        entry->gui = std::make_unique<DataViewNodeGui>(source, context);
        entry->gui->setPosition(position);
        if (size[0] > 0.0 && size[1] > 0.0)
            entry->gui->resize(size[0], size[1]);
        if (source) {
            auto* endpoint = dataViewEndpoint(source);
            // A DataView is presentation-only. Merely showing it in another
            // context must not alter the model interface. When the user draws
            // a cable, DataViewSocket forwards to the real sockets and Core's
            // normal connection validation creates the correctly directed
            // proxies up to the LCA of the two real endpoints.
            if (!endpoint || !refreshDataViewSockets(*entry))
                return nullptr;
        }

        if (source && (entry->sourcePathNode.empty() ||
                       entry->sourcePathAttribute.empty())) {
            core::BaseConnectable* endpoint =
                dynamic_cast<core::BaseConnectable*>(source);
            if (!endpoint)
                if (auto* param = dynamic_cast<core::BaseParams*>(source))
                    endpoint = param->toConnectable();
            for (unsigned depth = 0; endpoint && depth < 32; ++depth) {
                auto* proxy = dynamic_cast<core::BaseProxy*>(endpoint);
                if (!proxy) break;
                auto* target = proxy->getConnectable();
                if (!target || target == endpoint) break;
                endpoint = target;
            }
            if (endpoint) {
                // A DataNode is itself the public data endpoint. Its AST path
                // is the node name with an empty attribute, not Node.Node.
                if (auto* dataNode = dynamic_cast<core::BaseDataNode*>(endpoint)) {
                    if (entry->sourcePathNode.empty())
                        entry->sourcePathNode = dataNode->getName();
                    entry->sourcePathAttribute.clear();
                } else {
                    if (auto* owner = endpoint->getConnectableOwner())
                        if (entry->sourcePathNode.empty())
                            entry->sourcePathNode = owner->getName();
                    if (entry->sourcePathAttribute.empty())
                        entry->sourcePathAttribute = source->getName();
                }
            }
        }
        m_dataViews.push_back(entry);
        return entry;
    }

    // Reparent only the presentation. The original Data and its links retain
    // their owning context. Validate the entire source export path first.
    bool moveDataView(const DataViewPresentationPtr& entry,
                      core::ContainerContext* destination, const Vec2d& position) {
        if (!entry || !contextIsAlive(entry->context) || !contextIsAlive(destination))
            return false;
        auto* source = entry->source.source();
        if (!source) return false;
        entry->context = destination;
        entry->position = position;
        // Moving the presentation does not move its source in the model. Keep
        // the source-local identity so .view can resolve it without creating
        // a proxy solely for presentation metadata.
        if (entry->gui) {
            entry->gui->rebind(source, destination);
            entry->gui->setPosition(position);
        }
        refreshDataViewSockets(*entry);
        return true;
    }

    void removeDataView(const DataViewPresentationPtr& entry) {
        m_dataViews.erase(std::remove(m_dataViews.begin(), m_dataViews.end(), entry),
                          m_dataViews.end());
    }
    void restoreDataView(const DataViewPresentationPtr& entry) {
        if (!entry || !contextIsAlive(entry->context)) return;
        if (entry->source.source()) {
            if (!refreshDataViewSockets(*entry)) return;
        }
        if (std::find(m_dataViews.begin(), m_dataViews.end(), entry) == m_dataViews.end())
            m_dataViews.push_back(entry);
    }

    DataViewPresentationPtr findDataViewNode(ed::NodeId id) const {
        if (!id) return {};
        for (const auto& entry : m_dataViews)
            if (entry && entry->gui && entry->gui->getId() == id) return entry;
        return {};
    }

    DataViewPresentationPtr findDataViewPin(ed::PinId id) const {
        if (!id) return {};
        for (const auto& entry : m_dataViews) {
            if (!entry) continue;
            if ((entry->inputSocket && entry->inputSocket->getId() == id) ||
                (entry->outputSocket && entry->outputSocket->getId() == id))
                return entry;
        }
        return {};
    }

    // Routes are presentation hints, not model links. An existing model link
    // must not jump to a newly created Data View just because its original
    // socket is hidden. Only a cable explicitly drawn from the Data View may
    // use its alias pin.
    DataViewSocket* preferredDataViewSocket(BaseSocket* model, BaseSocket* peer,
                                            bool input) const {
        if (!model) return nullptr;
        auto* real = model->realSocket();
        auto* peerOwner = dataViewRealEndpoint(peer ? peer->getConnectable() : nullptr);
        for (const auto& entry : m_dataViews) {
            if (!entry || !entry->source.connected()) continue;
            auto* candidate = input ? entry->inputSocket.get()
                                    : entry->outputSocket.get();
            // After an AST reload, a cross-context model cable is rendered
            // through its public proxy socket. The DataView still aliases the
            // original socket; compare their unwrapped model endpoints rather
            // than requiring the two GUI socket objects to be identical.
            if (!candidate || !dataViewSocketsShareEndpoint(candidate, real) ||
                !hasDrawnPin(candidate->getId()))
                continue;
            const auto& selected = input ? entry->preferredInputPeers
                                         : entry->preferredOutputPeers;
            if (peerOwner) {
                auto it = selected.find(peerOwner);
                if (it != selected.end() && it->second->peer() == peerOwner)
                    return candidate;
            }
        }
        return nullptr;
    }

    void rememberDataViewConnection(ed::PinId aliasId, BaseSocket* remote) {
        auto entry = findDataViewPin(aliasId);
        if (!entry || !remote) return;
        auto* peer = dataViewRealEndpoint(remote->getConnectable());
        if (!peer) return;
        const bool input = entry->inputSocket &&
                           entry->inputSocket->getId() == aliasId;
        auto* actual = input ? entry->inputSocket.get()
                             : entry->outputSocket.get();
        if (!actual) return;
        // An endpoint's link is visually represented by only one chosen alias
        // for the given peer, even if the user created multiple DataViews.
        for (const auto& other : m_dataViews) {
            if (!other || other == entry) continue;
            auto* candidate = input ? other->inputSocket.get()
                                    : other->outputSocket.get();
            if (candidate && candidate->realSocket() == actual->realSocket()) {
                if (input) other->preferredInputPeers.erase(peer);
                else other->preferredOutputPeers.erase(peer);
            }
        }
        auto& routes = input ? entry->preferredInputPeers
                             : entry->preferredOutputPeers;
        routes.emplace(peer, std::make_unique<DataViewPeerReference>(peer));
    }

    void copyDataViewSource(core::BaseData* source) {
        if (auto* alias = dynamic_cast<core::BaseConnectableParam*>(source))
            source = alias->owningData();
        m_copiedDataViewSource.bind(source);
    }

    void requestDataView(core::BaseData* source) override {
        if (!source || !m_context_view || !contextIsAlive(m_context_view)) return;
        if (auto* proxy = dynamic_cast<core::BaseConnectableParam*>(source))
            source = proxy->owningData();
        if (!m_pendingViewSource.bind(source)) return;
        m_pendingViewContext = dataViewSourceContext(source);
        m_pendingViewPosition = m_dataViewPopupPosition + ImVec2(60.0f, 32.0f);
    }

    static const char* getDescription() {
        return "Explore and edit the live Assist graph as an interactive node canvas.";
    }

    void fitAll() { m_fit_all_requested = true; }
    void selectNode(BaseNodeGui* node) {
        if (!node) return;
        ed::SetCurrentEditor(m_Editor);
        ed::SelectNode(node->getId());
    }

    Params<ImRect> d_viewLocation;
    Params<double> d_menu_width;
    Params<bool> d_menu_visible;
    Params<bool> d_show_external;
    Params<bool> d_data_view;
    Params<bool> d_signal_view;
    Params<bool> d_show_internal_signals;
    Params<double> d_split_ratio;
    Params<bool> d_execution_panel_visible;
    Params<double> d_execution_panel_width;

    NodeView() : NodeView(false) {}

private:
    explicit NodeView(bool splitPane)
        : d_viewLocation(_init("viewLocation", "Saved position and zoom of the node editor viewport."))
        , d_menu_width(_init(200.0, "menu_width", "Width of the node editor side panel, in pixels."))
        , d_menu_visible(_init(true, "menu_visible", "Show the node editor side menu."))
        , d_show_external(_init(true, "show_external", "Show pins connected to components outside the current context."))
        , d_data_view(_init(false, "data_view", "Use the dedicated Data projection."))
        , d_signal_view(_init(false, "signal_view", "Use the dedicated Signals projection."))
        , d_show_internal_signals(_init(false, "show_internal_signals", "Show inactive/unconnected internal signals in the Signals projection."))
        , d_split_ratio(_init(0.5, "split_ratio", "Relative width of the data pane when both dedicated projections are enabled."))
        , d_execution_panel_visible(_init(false, "execution_panel_visible", "Show task execution order from AdvancedTimer."))
        , d_execution_panel_width(_init(320.0, "execution_panel_width", "Width of the task timeline, in pixels."))
        , m_reset_view_later(0)
        , m_save_view(true)
        , m_show_data_links(true)
        , m_show_signals(true)
        , m_show_tasks(true)
        , m_show_widget(true)
        , m_show_flow(false)
        , m_grouping_group(nullptr)
        , m_context_view(core::RootContext::getRootContext())
        , m_projection(GraphProjection::Mixed)
        , m_splitPane(splitPane)
        , m_tooltip(nullptr)
    {
        ed::Config config;
        config.SettingsFile = NULL;
        config.NavigateButtonIndex = ImGuiMouseButton_Right;
        config.ContextMenuButtonIndex = ImGuiMouseButton_Right;
        // The no-scroll canvas change removed the feedback that caused visible
        // camera/pin trembling. Restore continuous, cursor-anchored zoom
        // between wheel notches for a smoother visual transition.
        config.EnableSmoothZoom = true;
        config.SmoothZoomPower = 1.15f;

        m_Editor = ed::CreateEditor(&config);


        ed::SetCurrentEditor(m_Editor);
        auto& editorStyle = ed::GetStyle();
        editorStyle.Colors[ed::StyleColor_NodeBg] = ImVec4(0,0,0,0);
        editorStyle.FlowDuration = 0.1;

        m_task_color = Vec4f(0.15,0.15,0.15, 1.0);
        m_data_color = Vec4f(0.4, 0.08, 0.08, 1.0);
        m_group_color = Vec4f(0.18, 0.4, 0.08, 1.0);
        m_block_color = Vec4f(0.1, 0.0, 0.3, 1.0);

        m_resizePadding = 4.0f;

        m_reset_view_later = 5;
        m_change_context = true;

        if (!m_splitPane) {
            m_signalSplitView = std::unique_ptr<NodeView>(new NodeView(true));
            m_signalSplitView->m_parentView = this;
            m_signalSplitView->setProjection(GraphProjection::TaskFlow);
            m_signalSplitView->d_menu_width.setValue(0.0);
            m_signalSplitView->d_menu_visible.setValue(false);
        }
    }

public:
    ~NodeView() override
    {
        if (m_taskTimelineActive) setTaskTimelineActive(false);
        if (m_tooltip) m_tooltip->del_delete_callback(this);
        if (m_Editor)
        {
            ed::DestroyEditor(m_Editor);
            m_Editor = nullptr;
        }
    }

    virtual std::string getName()
    {
        return std::string("NodeView");
    }

    void testKeys() override {
        BaseCustomGUI::testKeys();
        const auto& io = ImGui::GetIO();
        // Presentation adapters own their document history; the usual runtime
        // editor keeps its existing node/link undo behavior.
        if (!presentationAdapter && io.KeyCtrl && !io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_Z)) undo();
        if (!presentationAdapter && io.KeyCtrl && (ImGui::IsKeyPressed(ImGuiKey_Y)
                           || (io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_Z)))) redo();
        //Ctrl+D
        if(testCtrl_plus_Key(ImGuiKey_D)) {
            std::map<BaseNodeGui*,core::BaseNode * > parentChildMap;

            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);


            // A selected DataView duplicates only its presentation, never
            // the original DataNode or any of its model connections.
            for(auto node: selectedNodes) {
                if (auto entry = findDataViewNode(node)) {
                    if (auto* source = entry->source.source()) {
                        const Vec2d offset = entry->position + Vec2d(36.0, 28.0);
                        auto duplicate = addDataView(source, entry->context, offset);
                        if (duplicate)
                            record({[this, duplicate]() { removeDataView(duplicate); },
                                    [this, duplicate]() { restoreDataView(duplicate); }});
                    }
                    continue;
                }
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                core::BaseNode::SPtr newNode = nodegui->duplicate(this);
                if (newNode) {
                    auto context = nodegui->getContext();
                    context->moveNode(newNode);
                    parentChildMap[nodegui] = newNode.get();
                }
            }
        }

        if(testCtrl_plus_Key(ImGuiKey_KeypadAdd)) {
            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);


            // Model-node traversal must never reinterpret DataView's NodeId
            // as an owning NodeActionGui pointer.
            for(auto node: selectedNodes) {
                if (findDataViewNode(node)) continue;
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                std::vector<ax::NodeEditor::Detail::Link*> local_links;
                reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindLinksForNode(nodegui->getId(),local_links);
                for (unsigned l=0;l<local_links.size();l++) {
                    if (local_links[l]->m_EndPin->m_Node->m_ID == nodegui->getId()) {
                        ed::SelectNode(local_links[l]->m_StartPin->m_Node->m_ID,true);
                    }
                }
            }
        }

        if(testCtrl_plus_Key(ImGuiKey_KeypadSubtract)) {
            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);


            // Model-node traversal must never reinterpret DataView's NodeId
            // as an owning NodeActionGui pointer.
            for(auto node: selectedNodes) {
                if (findDataViewNode(node)) continue;
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                std::vector<ax::NodeEditor::Detail::Link*> local_links;
                reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindLinksForNode(nodegui->getId(),local_links);
                for (unsigned l=0;l<local_links.size();l++) {
                    if (local_links[l]->m_StartPin->m_Node->m_ID == nodegui->getId()) {
                        ed::SelectNode(local_links[l]->m_EndPin->m_Node->m_ID,true);
                    }
                }
            }
        }

        if(testCtrl_plus_Key(ImGuiKey_KeypadMultiply)) {
            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);


            // Model-node traversal must never reinterpret DataView's NodeId
            // as an owning NodeActionGui pointer.
            for(auto node: selectedNodes) {
                if (findDataViewNode(node)) continue;
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                std::vector<ax::NodeEditor::Detail::Link*> local_links;
                reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindLinksForNode(nodegui->getId(),local_links);
                for (unsigned l=0;l<local_links.size();l++) {
                    if (local_links[l]->m_StartPin->m_Node->m_ID == nodegui->getId()) {
                        ed::SelectNode(local_links[l]->m_EndPin->m_Node->m_ID,true);
                    }

                    if (local_links[l]->m_EndPin->m_Node->m_ID == nodegui->getId()) {
                        ed::SelectNode(local_links[l]->m_StartPin->m_Node->m_ID,true);
                    }
                }
            }
        }
    }

    void setProjection(GraphProjection projection) { m_projection = projection; }
    GraphProjection getProjection() const { return m_projection; }

    inline void showLabel (const char* label) {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 25.0f); // ~35 caractères
        ImGui::TextUnformatted(label);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }

    void mouseClickPorts() {
        if (!ed::BeginCreate(ImColor(255, 255, 255), 2.0f)) {
            ed::EndCreate();
            return;
        }

        ed::PinId startPinId = 0, endPinId = 0;
        if (!ed::QueryNewLink(&startPinId, &endPinId)) {
            ed::EndCreate();
            return;
        }

        // Internal-data signal pins and generic task-policy listener pins are a
        // read-only diagnostic projection. Their IDs are model pointers, not
        // BaseSocket pointers, so never reinterpret them as editable sockets.
        if (m_frameGraph.isSyntheticSignalPin(startPinId)
            || m_frameGraph.isSyntheticSignalPin(endPinId)) {
            showLabel("Internal signal dependency (inspection only)");
            ed::RejectNewItem(ImColor(255, 180, 80), 1.0f);
            ed::EndCreate();
            return;
        }

        BaseSocket* startPin = startPinId.AsPointer<BaseSocket>();
        BaseSocket* endPin   = endPinId.AsPointer<BaseSocket>();
        if (!startPin || !endPin) {
            ed::RejectNewItem(ImColor(255, 128, 128), 1.0f);
            ed::EndCreate();
            return;
        }

        startPin = startPin->realSocket();
        endPin   = endPin->realSocket();

        std::stringstream srdtodst;
        std::stringstream dsttosrc;
        const bool compatible = startPin != endPin
            && (startPin->canConnect(endPin, &srdtodst)
                || endPin->canConnect(startPin, &dsttosrc));

        if (compatible) {
            showLabel("Release to create the connection");
            // AcceptNewItem() becomes true exactly on the release frame. Commit
            // immediately here: deferring the model mutation to the next frame
            // made the connection depend on hover surviving one extra rebuild.
            if (ed::AcceptNewItem(ImColor(128, 255, 128), 4.0f)) {
                startPin->connect(endPin);
                endPin->connect(startPin);
                rememberDataViewConnection(startPinId, endPin);
                rememberDataViewConnection(endPinId, startPin);
                recordConnection(startPin, endPin, true);
            }
        } else {
            std::string error_msg;
            if (srdtodst.str().size() && dsttosrc.str().empty()) {
                error_msg = srdtodst.str();
            } else if (srdtodst.str().empty() && dsttosrc.str().size()) {
                error_msg = dsttosrc.str();
            } else if (srdtodst.str().size() && dsttosrc.str().size()) {
                error_msg = std::string("Source to destination: ") + srdtodst.str()
                            + "\nDestination to source: " + dsttosrc.str();
            } else {
                error_msg = "These pin types are not compatible:\n";
                error_msg += startPin->type() ? "Destination: " : "Source: ";
                error_msg += core::helper::NameDecoder::decodeFullName(startPin->getSocketTypeInfo()) + "\n";
                error_msg += endPin->type() ? "Destination: " : "Source: ";
                error_msg += core::helper::NameDecoder::decodeFullName(endPin->getSocketTypeInfo()) + "\n";
            }
            showLabel(error_msg.c_str());
            ed::RejectNewItem(ImColor(255, 128, 128), 1.0f);
        }

        ed::EndCreate();
    }

    void menuDelete() {
        if (ed::BeginDelete()) {
            ed::LinkId linkId = 0;

            while (ed::QueryDeletedLink(&linkId)) {
                if (presentationAdapter) {
                    if (presentationLinkDeletion && presentationLinkDeletion(linkId,false)) {
                        if (ed::AcceptDeletedItem()) presentationLinkDeletion(linkId,true);
                    } else ed::RejectDeletedItem();
                    continue;
                }
                if (m_frameGraph.isSyntheticSignalLink(linkId)) {
                    // Internal signal dependency edges mirror installed task
                    // listeners and cannot be disconnected as ordinary links.
                    ed::RejectDeletedItem();
                    continue;
                }
                if (ed::AcceptDeletedItem()) {
                    auto* link = linkId.AsPointer<LinkGui>();
                    if (!link) continue;
                    recordConnection(link->getInputSocket(), link->getOutputSocket(), false);
                    m_user_delete_link.insert(link);
                }
            }

            ed::NodeId nodeId = 0;
            while (ed::QueryDeletedNode(&nodeId))
            {
                if (auto entry = findDataViewNode(nodeId)) {
                    if (ed::AcceptDeletedItem()) removeDataView(entry);
                    continue;
                }
                if (ed::AcceptDeletedItem())
                {
                    NodeActionGui * actiongui = nodeId.AsPointer<NodeActionGui>();
                    if (!actiongui) continue;
                    // Never mutate the model while the current FrameGraph is still
                    // being consumed.  SOFA/presentation children may point at GUI
                    // records owned by the node being removed; deleting here made
                    // processTreeResize()/processActions() walk dangling FrameNode
                    // children later in the very same draw.  Queue the deletion and
                    // apply it at the beginning of the next canvas frame, before the
                    // FrameGraph is rebuilt.
                    m_user_delete_node.insert(actiongui);
                }
            }
        }
        ed::EndDelete();
    }

    void processPendingDataViewCreation() {
        core::BaseData* source = m_pendingViewSource.source();
        core::ContainerContext* destination = m_pendingViewContext;
        const ImVec2 position = m_pendingViewPosition;
        m_pendingViewContext = nullptr;
        if (!source || !destination || !contextIsAlive(destination)) {
            m_pendingViewSource.reset();
            return;
        }

        const Vec2d canvasPosition = destination == m_context_view
            ? Vec2d(position.x, position.y) : Vec2d(60.0, 32.0);
        auto entry = addDataView(source, destination, canvasPosition);
        m_pendingViewSource.reset();
        if (!entry) {
            std::cerr << "[NodeView] Cannot create a Data View presentation.\n";
            return;
        }
        record({[this, entry]() { removeDataView(entry); },
                [this, entry]() { restoreDataView(entry); }});
    }

    void processPendingNodeCreation() {
        if (!m_pendingCreation.pending()) return;
        if (m_opened_frame) { m_pendingCreation = {}; return; }
        const detail::PendingNodeCreation request = m_pendingCreation;
        m_pendingCreation = {};
        if (!request.context || request.context != m_context_view) return;
        core::ContainerContext* destination = request.context;
        Vec2d position(request.position.x, request.position.y);
        // Determine the target before mutating the vector-backed node list.
        for (auto* existing : request.context->getNodes()) {
            auto* candidate = NodeEditor::toGui<ContextNodeGui>(existing);
            if (!candidate) continue;
            auto* group = candidate->can_group(ed::NodeId{}, request.position, this);
            if (!group || !group->getNodeContext()) continue;
            destination = group->getNodeContext();
            const ImVec2 local = request.position - ed::GetNodePosition(group->getId());
            position = Vec2d(local.x, local.y) - Vec2d(0, group->getHeaderSize()[1]);
            break;
        }
        if (!core::ObjectFactory::allows(request.entry, destination)) {
            std::cerr << "[NodeEditor] Component '"
                      << request.entry->getClassName()
                      << "' is not available in the selected context.\n";
            return;
        }
        auto node = core::ObjectFactory::create(request.entry);
        if (!node) {
            std::cerr << "[NodeEditor] Cannot create component '"
                      << request.entry->getClassName() << "'.\n";
            return;
        }
        if (!detail::commitCreatedNode(node, destination, position)) return;
        record({
            [node]() { node->setContainerContext(nullptr); },
            [node, destination, position]() {
                detail::commitCreatedNode(node, destination, position, false);
            }
        });
        // Keep the current camera unchanged when creating a component.
        // Explicit revealNode() navigation remains independent.
    }

    void processPendingGroupCreation() {
        if (!m_pendingGroupCreation.pending()) return;
        const detail::PendingGroupCreation request = m_pendingGroupCreation;
        m_pendingGroupCreation = {};
        if (!request.context || !contextIsAlive(request.context) || m_opened_frame)
            return;

        std::vector<detail::PendingGroupCreation::NodePosition> live;
        for (const auto& item : request.nodes)
            if (item.node && item.node->getContainerContext() == request.context)
                live.push_back(item);
        if (live.size() < 2) return;

        Vec2d groupPosition(std::numeric_limits<double>::infinity(),
                            std::numeric_limits<double>::infinity());
        for (const auto& item : live) {
            groupPosition[0] = std::min(groupPosition[0], item.absolute[0]);
            groupPosition[1] = std::min(groupPosition[1], item.absolute[1]);
        }
        groupPosition -= Vec2d(40.0, 60.0);

        auto group = std::make_shared<core::GroupNode>();
        group->setName("Group");
        request.context->moveNode(group);
        group->init();
        auto* groupGui = NodeEditor::toGui<ContextNodeGui>(group.get());
        if (groupGui) {
            groupGui->setPosition(groupPosition);
            groupGui->setLayout(FrameNodeLayout::TreeRoot);
            if (!groupGui->isExpanded()) groupGui->expand();
        }

        std::vector<core::BaseNode*> nodes;
        nodes.reserve(live.size());
        for (const auto& item : live) nodes.push_back(item.node);
        group->moveNodes(nodes);
        for (const auto& item : live)
            if (auto* gui = NodeEditor::toGui(item.node))
                gui->setPosition(item.absolute - groupPosition - Vec2d(0.0, 45.0));

        const GraphProjection historyProjection = m_projection;
        record({
            [group, context = request.context, live, historyProjection]() {
                for (const auto& item : live) {
                    context->moveNode(item.node);
                    setStoredPosition(NodeEditor::toGui(item.node), historyProjection,
                                      item.absolute);
                }
                group->setContainerContext(nullptr);
            },
            [group, context = request.context, live, groupPosition, historyProjection]() {
                context->moveNode(group);
                if (auto* gui = NodeEditor::toGui(group.get()))
                    setStoredPosition(gui, historyProjection, groupPosition);
                std::vector<core::BaseNode*> redoNodes;
                for (const auto& item : live) redoNodes.push_back(item.node);
                group->moveNodes(redoNodes);
                for (const auto& item : live)
                    if (auto* gui = NodeEditor::toGui(item.node))
                        setStoredPosition(gui, historyProjection,
                            item.absolute - groupPosition - Vec2d(0.0, 45.0));
            }
        });
    }

    std::vector<detail::PendingGroupCreation::NodePosition>
    selectedNodesForGroup() const {
        std::vector<ed::NodeId> ids(ed::GetSelectedObjectCount());
        const int count = ed::GetSelectedNodes(ids.data(), static_cast<int>(ids.size()));
        ids.resize(std::max(0, count));
        std::vector<detail::PendingGroupCreation::NodePosition> result;
        core::ContainerContext* common = nullptr;
        std::unordered_set<core::BaseNode*> seen;
        for (ed::NodeId id : ids) {
            const FrameNode* frame = findFrameNodeById(id);
            core::BaseNode* node = frame ? frame->model : nullptr;
            if (!node || !frame->gui || !seen.insert(node).second) continue;
            auto* context = node->getContainerContext();
            if (!context) continue;
            if (!common) common = context;
            if (context != common) return {};
            const ImVec2 position = ed::GetNodePosition(
                frame->frameId ? frame->frameId : frame->gui->getId());
            result.push_back({node, Vec2d(position.x, position.y)});
        }
        return result;
    }

    // Detect the background menu inside the canvas, but draw its ImGui popup
    // after ed::End() in a stable parent window.
    void actionContextMenu() {
        ed::Suspend();
        const bool requested = ed::ShowBackgroundContextMenu();
        ed::Resume();
        if (!requested) return;
        m_buffer.clear();
        m_creationLastVisibleLeaves.clear();
        m_creationPopupContext = m_context_view;
        m_creationFactoryContext = m_context_view;
        m_creationPopupRequested = true;
        openPopupPosition = ed::ScreenToCanvas(ImGui::GetMousePos());
        // Match the destination selected by processPendingNodeCreation,
        // including visible groups under the mouse.
        for (auto* existing : m_context_view->getNodes()) {
            auto* candidate = NodeEditor::toGui<ContextNodeGui>(existing);
            if (!candidate) continue;
            auto* group = candidate->can_group(ed::NodeId{}, openPopupPosition, this);
            if (!group || !group->getNodeContext()) continue;
            m_creationFactoryContext = group->getNodeContext();
            break;
        }
    }

    void drawCreatePopup() {
        if (m_creationPopupRequested) {
            ImGui::OpenPopup("Add Component");
            m_creationPopupRequested = false;
        }
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
        if (ImGui::BeginPopup("Add Component")) {
            if (m_contextMenuFactory) {
                m_contextMenuFactory->drawContextMenu(m_creationFactoryContext, openPopupPosition);
                ImGui::EndPopup();
                ImGui::PopStyleVar();
                return;
            }
            std::vector<MenuLeafHit<core::ClassEntry>> drawnLeafRects;
            m_creationPopupVisible = true;
            ImGui::InputText("##edit", &m_buffer);
            auto filter = to_lower(m_buffer);
            if (ImGui::BeginMenu("Create")) {
                for (const core::ObjectFactoryBase* factory :
                     core::ObjectFactory::getCreationFactories(m_creationFactoryContext)) {
                    auto parsed = NamespaceMapEntries<core::ClassEntry>::parse(factory->entries());
                    if (auto* entry = draw_menu_tree_contents<core::ClassEntry>(
                            parsed, filter.c_str(), &drawnLeafRects)) {
                        m_pendingCreation.queue(entry, m_creationPopupContext, openPopupPosition);
                        break;
                    }
                }
                ImGui::EndMenu();
            }
            if (auto* source = m_copiedDataViewSource.source()) {
                ImGui::Separator();
                if (ImGui::MenuItem("Paste Data View")) {
                    if (m_pendingViewSource.bind(source)) {
                        m_pendingViewContext = m_context_view;
                        m_pendingViewPosition = openPopupPosition;
                    }
                }
            }
            if (auto* group = dynamic_cast<GroupNodeGui*>(
                    NodeEditor::toGui(dynamic_cast<core::BaseNodeContext*>(m_context_view)))) {
                group->menuAction(this);
            }
            // ImGui can dismiss on mouse-down before MenuItem activates. Keep
            // the visible leaf rectangles so that click can still select.
            m_creationLastVisibleLeaves = std::move(drawnLeafRects);
            ImGui::EndPopup();
        } else if (m_creationPopupVisible) {
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !m_pendingCreation.pending()) {
                if (auto* entry = menuLeafAt(m_creationLastVisibleLeaves, ImGui::GetMousePos()))
                    m_pendingCreation.queue(entry, m_creationPopupContext, openPopupPosition);
            }
            m_creationLastVisibleLeaves.clear();
            m_creationPopupVisible = false;
        }
        ImGui::PopStyleVar();
    }

    void actionDoubleClick(MainWindow * /*mw*/) {
        // A NodeId can remain cached by the editor across a context change.
        // Never reinterpret that stale id as a new double click on Back.
        if (m_navigationChangedThisFrame) return;
        // ax::NodeEditor delivers the double-click in its own interaction
        // pass. ImGui's mouse double-click flag is not guaranteed to remain
        // set after that pass; the backend NodeId/PinId is authoritative.
        // Backend IDs may outlive the model/presentation objects they once
        // represented (notably after reloading a SOFA scene or changing a
        // focused subframe). Never cast a raw ID back to an owning C++ object.
        // Resolve it against the freshly built frame graph instead.
        const ed::NodeId nodeid = ed::GetDoubleClickedNode();
        if (nodeid) {
            // Use the same ID-to-action resolution as node menus. In a nested
            // graph, the rendered ID can belong to a SOFA tree placeholder or
            // a context projection rather than to the persistent action GUI.
            // The flat projection iteration previously skipped those nodes,
            // and also discarded ordinary nodes without a separate actionGui.
            if (NodeActionGui* action = resolveFrameActionGui(nodeid))
                action->doubleClickAction(this);
        }

        // A node action can switch contexts. Do not process a pin event from
        // the old canvas after that navigation, and never reinterpret stale
        // or synthetic signal PinIds as BaseSocket pointers.
        if (m_navigationChangedThisFrame) return;
        const ed::PinId pinid = ed::GetDoubleClickedPin();
        if (!pinid) return;
        for (FrameNode* frame : m_frameGraph.nodes(m_projection)) {
            if (!frame) continue;
            for (FramePin* pin : frame->pins) {
                if (!pin) continue;
                if (pin->inputSocket && ed::PinId(pin->inputSocket) == pinid) {
                    FramePin::socketDoubleClick(pin->inputSocket);
                    return;
                }
                if (pin->outputSocket && ed::PinId(pin->outputSocket) == pinid) {
                    FramePin::socketDoubleClick(pin->outputSocket);
                    return;
                }
            }
        }
    }

    // Read node-editor's right-click event while its canvas is active, but
    // render the actual ImGui popup after ed::End(). This is the same lifecycle
    // fix used by Add Component: node-editor input processing can otherwise
    // dismiss the popup before its button/MenuItem receives the click.
    void actionNodeMenu(MainWindow * /*mw*/) {
        if (!m_contextTaskName.empty()) return;
        ed::Suspend();
        ed::NodeId requestedId;
        const bool requested = ed::ShowNodeContextMenu(&requestedId);
        ed::Resume();
        // Some SOFA TreeBranch placeholders are outside the native backend's
        // ordinary model-node hit test. Use the already-rendered frame-node
        // rectangles on right-button release if the native query missed them.
        // Avoid turning right-button panning into a context-menu request.
        bool fallback = false;
        if ((!requested || !requestedId) &&
            ImGui::IsMouseReleased(ImGuiMouseButton_Right) &&
            !ed::GetHoveredPin() && getClipRect().Contains(ImGui::GetMousePos())) {
            const ImVec2 drag = ImGui::GetMouseDragDelta(ImGuiMouseButton_Right);
            if (drag.x * drag.x + drag.y * drag.y < 9.0f) {
                if (FrameNode* frame = localNodeUnderMouse()) {
                    requestedId = frame->frameId ? frame->frameId :
                        (frame->gui ? frame->gui->getId() : ed::NodeId::Invalid);
                    fallback = static_cast<bool>(requestedId);
                }
            }
        }
        if ((!requested && !fallback) || !requestedId) return;
        m_contextNodeId = requestedId;
        m_groupPopupSelection = selectedNodesForGroup();
        m_dataViewPopupPosition = ed::ScreenToCanvas(ImGui::GetMousePos());
        m_nodePopupRequested = true;
        m_nodePopupAttachmentRectValid = false;
    }

    // SOFA's Attach/Detach is a persistent BaseNodeGui capability, not a
    // property of the inert TreeBranch action placeholder. Use the GUI owner
    // for the mutation and keep the whole action inside the popup input pass.
    bool commitPopupAttachment(ed::NodeId id) {
        BaseNodeGui* visualGui = nullptr;
        if (!resolveFrameActionGui(id, &visualGui) ||
            !visualGui || !visualGui->canToggleAttachment())
            return false;
        const bool detached = visualGui->presentationDetached();
        visualGui->setPresentationDetached(!detached);
        m_nodePopupAttachmentRectValid = false;
        return true;
    }

    void drawNodePopup() {
        if (m_nodePopupRequested) {
            ImGui::OpenPopup("Node Menu");
            m_nodePopupRequested = false;
        }
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
        // Value widgets can request a width based on available space. A popup
        // with auto sizing and no upper bound feeds that width back every frame.
        ImGui::SetNextWindowSizeConstraints(ImVec2(240.0f, 0.0f),
                                            ImVec2(480.0f, std::numeric_limits<float>::max()));
        if (ImGui::BeginPopup("Node Menu")) {
            m_nodePopupVisible = true;
            BaseNodeGui* visualGui = nullptr;
            NodeActionGui* actiongui = resolveFrameActionGui(m_contextNodeId, &visualGui);
            if (m_contextMenuFactory) {
                if (!m_contextTaskName.empty()) {
                    m_contextMenuFactory->drawTaskMenu(m_contextTaskNode,m_contextTaskName);
                    ImGui::EndPopup();
                    ImGui::PopStyleVar();
                    return;
                }
                core::BaseNode* node = nullptr;
                if (const FrameNode* frame = findFrameNodeById(m_contextNodeId))
                    node = frame->model;
                if (node) m_contextMenuFactory->drawNodeMenu(node);
                ImGui::EndPopup();
                ImGui::PopStyleVar();
                return;
            }
            if (auto entry = findDataViewNode(m_contextNodeId)) {
                if (auto* source = entry->source.source())
                    if (ImGui::MenuItem("Copy Data View reference"))
                        copyDataViewSource(source);
                if (ImGui::MenuItem("Remove Data View")) {
                    removeDataView(entry);
                    ImGui::CloseCurrentPopup();
                }
                ImGui::TextDisabled("Presentation alias (original Data preserved)");
            } else if (const FrameNode* frame = findFrameNodeById(m_contextNodeId);
                       frame && frame->model && ImGui::MenuItem("Rename")) {
                m_nodeRenameTarget = frame->model->getWptr();
                m_nodeRenameName = frame->model->getName();
                m_nodeRenameInvalid = false;
                m_nodeRenamePopupRequested = true;
                m_nodePopupAttachmentRectValid = false;
            } else if (!actiongui) {
                // Never cast/reuse a stale pointer-valued NodeId.
                ImGui::CloseCurrentPopup();
            } else if (auto* exported =
                           dynamic_cast<BaseExternalNodePin::NodeExportedContainer*>(actiongui)) {
                FramePin::drawExternalMenuContents(exported->pin());
            } else {
                bool attachPressed = false;
                if (m_groupPopupSelection.size() > 1 &&
                    ImGui::MenuItem("Create group")) {
                    m_pendingGroupCreation.context =
                        m_groupPopupSelection.front().node->getContainerContext();
                    m_pendingGroupCreation.nodes = m_groupPopupSelection;
                    ImGui::CloseCurrentPopup();
                }
                if (visualGui && visualGui->canToggleAttachment()) {
                    const char* label = visualGui->presentationDetached() ? "Attach" : "Detach";
                    // Press on mouse-down as well as on the normal Button
                    // release: a popup can be dismissed by its owner window
                    // before ImGui sees the release-frame activation.
                    const bool clicked = ImGui::Button(label);
                    const ImVec2 a = ImGui::GetItemRectMin();
                    const ImVec2 b = ImGui::GetItemRectMax();
                    m_nodePopupAttachmentMin = a;
                    m_nodePopupAttachmentMax = b;
                    m_nodePopupAttachmentId = m_contextNodeId;
                    m_nodePopupAttachmentRectValid = true;
                    attachPressed = clicked ||
                        (ImGui::IsItemHovered() &&
                         ImGui::IsMouseClicked(ImGuiMouseButton_Left));
                    if (attachPressed && commitPopupAttachment(m_contextNodeId))
                        ImGui::CloseCurrentPopup();
                    ImGui::Separator();
                } else {
                    m_nodePopupAttachmentRectValid = false;
                }
                if (!attachPressed) {
                    // Attached SOFA TreeBranch rows use a lightweight action
                    // placeholder. Layout, however, belongs to their real
                    // persistent GUI so the Graph choice can open that subframe.
                    // Keep the normal undo history for both kinds of rows.
                    if (auto* gui = visualGui ? visualGui
                                              : dynamic_cast<BaseNodeGui*>(actiongui)) {
                        const auto before = gui->getLayout();
                        if (gui->drawLayoutMenu()) {
                            const auto after = gui->getLayout();
                            record({[gui, before]() { gui->setLayout(before); },
                                    [gui, after]() { gui->setLayout(after); }});
                        }
                    } else {
                        actiongui->drawLayoutMenu();
                    }
                    // The placeholder's attach action has already been
                    // presented via visualGui, so don't render it twice.
                    if (!(visualGui && visualGui != dynamic_cast<BaseNodeGui*>(actiongui) &&
                          visualGui->canToggleAttachment()))
                        actiongui->menuAction(this);
                }
            }
            ImGui::EndPopup();
        } else {
            m_contextTaskName.clear();
            m_contextTaskNode = nullptr;
            // Same lost-mousedown recovery as Add Component, but for the
            // single state-changing SOFA attachment action. Validate the
            // target against *this frame's* graph before touching the GUI.
            if (m_nodePopupVisible && m_nodePopupAttachmentRectValid &&
                ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
                m_nodePopupAttachmentId == m_contextNodeId) {
                const ImVec2 mouse = ImGui::GetMousePos();
                if (mouse.x >= m_nodePopupAttachmentMin.x &&
                    mouse.x <= m_nodePopupAttachmentMax.x &&
                    mouse.y >= m_nodePopupAttachmentMin.y &&
                    mouse.y <= m_nodePopupAttachmentMax.y)
                    commitPopupAttachment(m_nodePopupAttachmentId);
            }
            m_nodePopupAttachmentRectValid = false;
            m_nodePopupVisible = false;
        }
        ImGui::PopStyleVar();
    }

    void drawNodeRenamePopup() {
        if (m_nodeRenamePopupRequested) {
            ImGui::OpenPopup("Rename component");
            m_nodeRenamePopupRequested = false;
        }

        m_nodeRenamePopupVisible = ImGui::BeginPopupModal(
            "Rename component", nullptr,
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings);
        if (!m_nodeRenamePopupVisible) return;

        auto node = m_nodeRenameTarget.lock();
        if (node && node->getContainerContext()) {
            const std::string defaultName = node->getClassName();
            ImGui::TextUnformatted("New name");
            if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 24.0f);
            if (ImGui::InputTextWithHint("##new_name", defaultName.c_str(), &m_nodeRenameName,
                                         ImGuiInputTextFlags_EnterReturnsTrue |
                                             ImGuiInputTextFlags_AutoSelectAll)) {
                auto& name = node->d_name;
                const std::string& requestedName = m_nodeRenameName.empty()
                    ? defaultName : m_nodeRenameName;
                m_nodeRenameInvalid = !name.beginEdit().update(requestedName);
                name.endEdit();
                if (m_nodeRenameInvalid)
                    ImGui::SetKeyboardFocusHere(-1);
                else
                    ImGui::CloseCurrentPopup();
            }
            if (m_nodeRenameInvalid)
                ImGui::TextUnformatted("Enter a name without / @ ~ . #.");
            if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
                ImGui::CloseCurrentPopup();
        } else {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // Like node/background menus, pin menus must be drawn *after* ed::End().
    // Opening BeginPopup while the canvas is active gives it an incompatible
    // ID/window owner, so nested controls can lose focus and dismiss the menu.
    void actionPinMenu(MainWindow * /*mw*/) {
        ed::Suspend();
        ed::PinId requestedId;
        const bool requested = ed::ShowPinContextMenu(&requestedId);
        ed::Resume();
        if (!requested || !requestedId) return;
        m_contextPinId = requestedId;
        m_dataViewPopupPosition = ed::ScreenToCanvas(ImGui::GetMousePos());
        m_pinPopupRequested = true;
    }

    void drawPinPopup() {
        if (m_pinPopupRequested) {
            ImGui::OpenPopup("Pin Menu");
            m_pinPopupRequested = false;
        }
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
        if (ImGui::BeginPopup("Pin Menu")) {
            m_pinPopupVisible = true;
            // Pin IDs contain pointers. Only dereference a socket which was
            // submitted in the present frame (never a deleted model owner).
            if (!m_contextPinId || !m_drawnPinIds.count(m_contextPinId.Get())
                || m_frameGraph.isSyntheticSignalPin(m_contextPinId)) {
                // Synthetic TaskFlow signal pin IDs are not BaseSocket pointers.
                ImGui::CloseCurrentPopup();
            } else if (auto* socket = m_contextPinId.AsPointer<BaseSocket>()) {
                if (m_contextMenuFactory) {
                    for (auto* node : m_frameGraph.nodes(GraphProjection::Mixed))
                        for (auto* pin : node->pins)
                            if (pin && pin->gui == socket->get_pin()
                                && m_contextMenuFactory->drawPinMenu(node->model, *pin, socket->type() == INPUT)) {
                                ImGui::EndPopup();
                                ImGui::PopStyleVar();
                                return;
                            }
                }
                if (auto entry = findDataViewPin(m_contextPinId)) {
                    if (auto* original = socket->realSocket())
                        FramePin::drawSocketMenuContents(original);
                    if (auto* source = entry->source.source()) {
                        ImGui::Separator();
                        if (ImGui::MenuItem("Create another Data View"))
                            requestDataView(source);
                        if (ImGui::MenuItem("Copy Data View reference"))
                            copyDataViewSource(source);
                    }
                } else if (FramePin* framePin = m_frameGraph.findPin(socket->get_pin())) {
                    if (framePin->externalGui)
                        FramePin::drawExternalMenuContents(framePin->externalGui);
                    else
                        FramePin::drawSocketMenuContents(socket);

                    // The alias action is equally valid for an ordinary data
                    // socket and for the public export of a folded context.
                    auto* endpoint = socket->getConnectable();
                    for (unsigned depth = 0; depth < 32; ++depth) {
                        auto* proxy = dynamic_cast<core::BaseProxy*>(endpoint);
                        if (!proxy) break;
                        auto* target = proxy->getConnectable();
                        if (!target || target == endpoint) break;
                        endpoint = target;
                    }
                    auto* source = dynamic_cast<core::BaseData*>(endpoint);
                    if (auto* param = dynamic_cast<core::BaseConnectableParam*>(endpoint))
                        source = param->owningData();
                    if (source) {
                        ImGui::Separator();
                        if (ImGui::MenuItem("Create Data View"))
                            requestDataView(source);
                        if (ImGui::MenuItem("Copy Data View reference"))
                            copyDataViewSource(source);
                    }
                } else {
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::EndPopup();
        } else {
            m_pinPopupVisible = false;
        }
        ImGui::PopStyleVar();
    }

    const ImRect& getClipRect() { return reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect(); }

    void refreshHoverTooltip() {
        const ed::PinId pinId = ed::GetHoveredPin();
        if (pinId && !m_frameGraph.isSyntheticSignalPin(pinId)) {
            if (auto* socket = pinId.AsPointer<BaseSocket>()) {
                if (auto* owner = socket->getConnectable())
                    draw_tool_tip(owner, [socket]() { FramePin::drawSocketInsight(socket); });
                return;
            }
        }

        const ed::NodeId nodeId = ed::GetHoveredNode();
        if (!nodeId || pinId) return;
        if (const FrameNode* frame = findFrameNodeById(nodeId))
            frame->requestTooltip(this);
    }

    void showWidgets(int tabs_y) {
        // Widgets are true post-node overlays. They no longer participate in
        // node measurement, so previews can never grow the persistent node box.
        // FrameNode::renderWidget() maps the model rectangle to screen space and
        // blocks canvas gestures when the widget itself owns the mouse.
        for (FrameNode* node : m_frameGraph.roots())
            if (EditorFrameGraph::accepts(m_projection, node->domain))
                node->renderWidget(tabs_y,this);
        for (const auto& node : m_dataViewFrames)
            if (node && EditorFrameGraph::accepts(m_projection, node->domain))
                node->renderWidget(tabs_y, this);
    }

    // A link may cross the viewport with both endpoints offscreen. Cache its
    // canvas-space endpoint bounds after an actual submission, then retain them
    // while its owning nodes are culled. Missing/stale link information ALWAYS
    // disables culling rather than risking the loss of a visible cable.
    struct CachedLinkBounds {
        BaseSocket* input = nullptr;
        BaseSocket* output = nullptr;
        ImVec2 first{0.0f, 0.0f};
        ImVec2 second{0.0f, 0.0f};
    };

    void updateLinkVisibilityCache() {
        if (m_cullContext != m_context_view || m_cullProjection != m_projection) {
            m_visibleLinkBounds.clear();
            m_cullContext = m_context_view;
            m_cullProjection = m_projection;
        }
        std::unordered_set<LinkGui*> currentLinks;
        for (FrameLink* link : m_frameGraph.links(m_projection))
            if (link && link->gui) currentLinks.insert(link->gui);
        for (auto it = m_visibleLinkBounds.begin(); it != m_visibleLinkBounds.end();) {
            if (!currentLinks.count(it->first))
                it = m_visibleLinkBounds.erase(it);
            else
                ++it;
        }
    }

    // Called after ed::Link() has been submitted. This remains valid in canvas
    // coordinates when the camera pans. Never overwrite a valid cached curve
    // with missing geometry from a frame whose endpoints were deliberately
    // culled.
    void captureLinkVisibilityBounds() {
        for (FrameLink* frameLink : m_frameGraph.links(m_projection)) {
            if (!frameLink || !frameLink->gui) continue;
            LinkGui* gui = frameLink->gui;
            ImVec2 first{}, second{};
            if (ed::GetLinkEndpoints(gui->getId(), &first, &second))
                m_visibleLinkBounds[gui] =
                    {gui->getInputSocket(), gui->getOutputSocket(), first, second};
        }
    }

    bool linkMayAffectViewport(LinkGui* link,
                               const ImVec2& clipMin,
                               const ImVec2& clipMax) const {
        if (!link) return true;
        const auto saved = m_visibleLinkBounds.find(link);
        // The first frame, a changed endpoint, or a newly-created link is
        // deliberately submitted once so the backend can establish exact pin
        // geometry. Culling is only based on a complete previous frame.
        if (saved == m_visibleLinkBounds.end() ||
            saved->second.input != link->getInputSocket() ||
            saved->second.output != link->getOutputSocket())
            return true;

        const ImVec2 a = ed::CanvasToScreen(saved->second.first);
        const ImVec2 b = ed::CanvasToScreen(saved->second.second);
        const ImVec2 lineMin(std::min(a.x, b.x), std::min(a.y, b.y));
        const ImVec2 lineMax(std::max(a.x, b.x), std::max(a.y, b.y));
        // Backward and cross-row links can route beyond the endpoint box. Add
        // both a full viewport and a distance-proportional allowance so those
        // Bezier shoulders remain conservative even for extremely long links.
        const float viewportMargin = std::max(400.0f,
            std::max(clipMax.x - clipMin.x, clipMax.y - clipMin.y));
        const float routeExcursion = std::max(std::abs(a.x - b.x) * 0.5f,
                                              std::abs(a.y - b.y) * 0.25f);
        const float margin = viewportMargin + routeExcursion;
        return !(lineMax.x + margin < clipMin.x ||
                 lineMin.x - margin > clipMax.x ||
                 lineMax.y + margin < clipMin.y ||
                 lineMin.y - margin > clipMax.y);
    }

    bool rootCanBeCulled(const FrameNode* root,
                         const ImVec2& clipMin, const ImVec2& clipMax,
                         const std::unordered_set<LinkGui*>& activeLinks,
                         const std::unordered_set<const FrameNode*>& connectedRoots,
                         bool unresolvedLinkEndpoint) const {
        if (!root || !root->gui || !root->gui->p_visible.getValue())
            return false;
        // TaskFlow contains synthetic signal links whose endpoint geometry is
        // not represented in the regular LinkGui cache. Keep every TaskFlow
        // root submitted until synthetic link bounds are handled explicitly.
        if (m_projection == GraphProjection::TaskFlow)
            return false;
        // Re-entering a context must submit every potential selected node
        // before restoring its saved selection, even when currently offscreen.
        if (m_selectionRestorePending || ed::GetSelectedObjectCount() > 0)
            return false;
        std::function<bool(const FrameNode*)> hasDetached = [&](const FrameNode* frame) {
            if (!frame) return false;
            if (frame->detached) return true;
            for (const FrameNode* child : frame->children)
                if (hasDetached(child)) return true;
            return false;
        };
        if (hasDetached(root)) return false;

        // A link is live only when both rendered endpoint pins are submitted.
        // The owning roots are computed once per frame from the resolved SOFA
        // presentation routes, including folded/exported proxy pins. Do not
        // cull an incident root even when the original link belongs to a
        // different persistent GUI. Unknown routes must remain conservative.
        if (unresolvedLinkEndpoint || connectedRoots.count(root) != 0)
            return false;

        const Vec2d position = root->gui->p_position.getValue();
        const Vec2d size = root->gui->p_size.getValue();
        if (!std::isfinite(position[0]) || !std::isfinite(position[1]) ||
            !std::isfinite(size[0]) || !std::isfinite(size[1]))
            return false;
        const ed::NodeId id = root->frameId ? root->frameId : root->gui->getId();
        if (!id) return false;
        const ImVec2 backendSize = ed::GetNodeSize(id);
        // Ordinary free nodes may intentionally keep p_size unset and let the
        // backend measure their content. The previous complete frame is still
        // authoritative geometry for viewport culling; requiring persistent
        // p_size here silently disabled culling for every such node.
        const float width = std::max(static_cast<float>(std::max(0.0, size[0])),
                                     backendSize.x);
        const float height = std::max(static_cast<float>(std::max(0.0, size[1])),
                                      backendSize.y);
        if (width <= 1.0f || height <= 1.0f) return false;
        constexpr float margin = 80.0f; // screen pixels, accommodates pins/headers
        const ImVec2 min = ed::CanvasToScreen(
            ImVec2(static_cast<float>(position[0]), static_cast<float>(position[1])));
        const ImVec2 max = ed::CanvasToScreen(
            ImVec2(static_cast<float>(position[0]) + width,
                   static_cast<float>(position[1]) + height));
        if (!(max.x + margin < clipMin.x || min.x - margin > clipMax.x ||
              max.y + margin < clipMin.y || min.y - margin > clipMax.y))
            return false;

        // The node itself is offscreen. Never cull a connected root: the
        // backend needs its offscreen pins submitted for links to stay visible
        // when panning (especially across the left viewport boundary).
        // This is conservative, but never hides a real connection.
        std::unordered_set<LinkGui*> attachedLinks;
        root->collectLinks(attachedLinks);
        for (LinkGui* link : attachedLinks)
            if (link && activeLinks.count(link)) return false;

        return true;
    }

    inline void showNodes() {
        auto & m_links = NodeEditor::getContext()->m_links;
        m_links.clear();
        updateLinkVisibilityCache();

        const ImDrawList* drawList = ImGui::GetWindowDrawList();
        const ImVec2 clipMin = drawList->GetClipRectMin();
        const ImVec2 clipMax = drawList->GetClipRectMax();
        std::unordered_set<LinkGui*> activeLinks;
        for (FrameLink* link : m_frameGraph.links(m_projection)) {
            if (!link || !link->gui) continue;
            if (!linkMayAffectViewport(link->gui, clipMin, clipMax)) continue;
            m_links.insert(link->gui);
            activeLinks.insert(link->gui);
        }

        // Resolve visual link owners only once, not once per offscreen root.
        // This also handles the last visible SofaNode that owns a promoted pin
        // instead of the original hidden SOFA component.
        std::unordered_set<const FrameNode*> connectedRoots;
        bool unresolvedLinkEndpoint = false;
        if (m_projection != GraphProjection::TaskFlow) {
            for (FrameLink* link : m_frameGraph.links(m_projection)) {
                if (!link || !link->gui || !activeLinks.count(link->gui)) continue;
                const SofaResolvedLinkRoute route = m_frameGraph.resolveSofaLinkRoute(*link);
                const auto protectAncestors = [&connectedRoots](const FrameNode* endpoint) {
                    for (const FrameNode* node = endpoint; node; node = node->parent)
                        connectedRoots.insert(node);
                };
                // Keep both the actual pin owners and their presentation
                // owners submitted. An offscreen cable may use its ordinary
                // socket or a promoted SOFA proxy; neither endpoint may be
                // lost merely because its icon leaves the viewport.
                protectAncestors(link->input ? link->input->ownerNode : nullptr);
                protectAncestors(link->output ? link->output->ownerNode : nullptr);
                protectAncestors(route.visibleInput);
                protectAncestors(route.visibleOutput);
                const FrameNode* resolvedInput = route.visibleInput
                    ? route.visibleInput : (link->input ? link->input->ownerNode : nullptr);
                const FrameNode* resolvedOutput = route.visibleOutput
                    ? route.visibleOutput : (link->output ? link->output->ownerNode : nullptr);
                if (!resolvedInput || !resolvedOutput)
                    unresolvedLinkEndpoint = true;
            }
        }

        // FrameGraph::build() already notified these links in this visibility
        // epoch. Repeating it per draw duplicates the socket traversal.

        // Then draw nodes in the same effective Z order used by the backend
        // hit-test.  A selected node that was brought to front is therefore
        // visually submitted after its peers as well.
        std::function<float(const FrameNode*)> subtreeZ = [&](const FrameNode* node) -> float {
            if (!node) return 0.0f;
            float z = node->gui ? ed::GetNodeZPosition(node->gui->getId()) : 0.0f;
            for (const FrameNode* child : node->children)
                z = std::max(z, subtreeZ(child));
            return z;
        };
        // Sorting must never re-traverse whole subtrees for each comparison:
        // take one Z snapshot per visible root, then sort just those keys.
        std::vector<std::pair<float, FrameNode*>> orderedRoots;
        orderedRoots.reserve(m_frameGraph.roots().size());
        for (FrameNode* root : m_frameGraph.roots())
            orderedRoots.emplace_back(subtreeZ(root), root);
        std::stable_sort(orderedRoots.begin(), orderedRoots.end(), [](const auto& a, const auto& b) {
            return a.first < b.first;
        });
        m_culledRootCount = 0;
        for (const auto& [z, node] : orderedRoots) {
            if (!node || !EditorFrameGraph::accepts(m_projection, node->domain))
                continue;
            if (rootCanBeCulled(node, clipMin, clipMax, activeLinks,
                                connectedRoots, unresolvedLinkEndpoint)) {
                ++m_culledRootCount;
                continue;
            }
            node->draw(this);
        }

        // Draw the temporarily lifted child last, above the source group.
        // Its original tree/canvas renderer has already skipped it, so the
        // native node ID and its pin IDs are submitted exactly once.
        if (m_ctrl_group_lift.gui && m_ctrl_group_lift.moved)
            if (FrameNode* lifted = m_frameGraph.findNode(m_ctrl_group_lift.gui))
                if (lifted->floatingGroupDrag) lifted->draw(this);
    }


    // Data Views are view-only native editor nodes. A view in the opened
    // context is a free graph node; a view in a previewed tree context must
    // join that FrameNode's children so tree measurement and drawing include
    // its row. Neither path adds a node to the Core model.
    void prepareDataViewFrames() {
        m_dataViewFrames.clear();
        if (m_projection == GraphProjection::TaskFlow) return;
        for (const auto& entry : m_dataViews) {
            // A saved view may outlive its context after a scene reload.
            // Validate the pointer before casting or rebinding it.
            if (!entry || !contextIsAlive(entry->context)) continue;
            FrameNode* treeParent = nullptr;
            if (entry->context != m_context_view) {
                auto* contextNode = dynamic_cast<core::BaseNode*>(entry->context);
                treeParent = contextNode ? m_frameGraph.findNode(contextNode) : nullptr;
                if (!treeParent || (treeParent->layout != FrameNodeLayout::TreeRoot &&
                                    treeParent->layout != FrameNodeLayout::TreeBranch))
                    continue;
            }
            auto* source = entry->source.source();
            if (!entry->gui) {
                entry->gui = std::make_unique<DataViewNodeGui>(source, entry->context);
                entry->gui->setPosition(entry->position);
            } else {
                entry->gui->rebind(source, entry->context);
            }
            refreshDataViewSockets(*entry);

            auto frame = std::make_unique<FrameNode>();
            frame->graph = &m_frameGraph;
            frame->gui = entry->gui.get();
            frame->actionGui = entry->gui.get();
            frame->layout = treeParent ? FrameNodeLayout::TreeLeaf : FrameNodeLayout::NoLayout;
            frame->parent = treeParent;
            frame->allowTreeResize = !treeParent;
            frame->domain = GraphDomain::Data;
            frame->title = "@" + std::string(source ? source->getName() :
                (entry->sourcePathNode.empty() ? "Disconnected" :
                 entry->sourcePathNode + "." + entry->sourcePathAttribute));
            frame->widget = source ? visual::get_widget(source) : nullptr;
            frame->resolveColor = [](BaseNodeViewer*) {
                return Vec4f(0.10, 0.38, 0.35, 0.97);
            };
            auto* dataViewGui = entry->gui.get();
            frame->drawResize = [dataViewGui](BaseNodeViewer* view) {
                dataViewGui->drawResize(view);
            };
            frame->translatePersistent = [dataViewGui](Vec2d offset) {
                dataViewGui->translate(offset);
            };

            if (source) {
                const auto* hint = source->internalData().get<SocketTypeColorHint>();
                std::string type = hint && !hint->typeName().empty()
                    ? hint->typeName()
                    : core::helper::NameDecoder::decodeFullName(source->getDataTypeInfo());
                std::string compact;
                for (std::size_t i = 0; i < type.size();) {
                    const unsigned char ch = static_cast<unsigned char>(type[i]);
                    if (std::isalpha(ch) || ch == '_') {
                        const std::size_t begin = i++;
                        while (i < type.size()) {
                            const unsigned char next = static_cast<unsigned char>(type[i]);
                            if (!std::isalnum(next) && next != '_') break;
                            ++i;
                        }
                        if (i + 1 < type.size() && type[i] == ':' && type[i + 1] == ':') {
                            i += 2;
                            continue;
                        }
                        compact.append(type, begin, i - begin);
                    } else compact += type[i++];
                }
                frame->subtitle = std::move(compact);

                auto* endpoint = dataViewEndpoint(source);
                if (endpoint)
                    frame->model = dynamic_cast<core::BaseNode*>(
                        endpoint->getConnectableOwner());
            }

            if (entry->inputSocket || entry->outputSocket) {
                auto pin = std::make_unique<FramePin>();
                pin->model = source;
                pin->gui = &entry->outputPin;
                pin->ownerNode = frame.get();
                pin->domain = GraphDomain::Data;
                pin->presentationOnly = true;
                entry->outputPin.buildFrame(*pin);
                frame->pins.push_back(pin.get());
                frame->directPins.push_back(pin.get());
                frame->ownedPins.push_back(std::move(pin));
                frame->finalizePins();
            }

            if (treeParent)
                treeParent->children.push_back(frame.get());
            m_dataViewFrames.push_back(std::move(frame));
        }
    }

    void drawDataViewNodes() {
        for (const auto& frame : m_dataViewFrames)
            if (frame && !frame->parent)
                frame->draw(this);
    }

    // Reference guide is purely an overlay, not a native link or model edge.
    // Only use a source pin / public proxy actually rendered in this context.
    void drawDataViewReferences() {
        if (m_projection == GraphProjection::TaskFlow) return;
        for (const auto& entry : m_dataViews) {
            if (!entry || !entry->gui || entry->context != m_context_view) continue;
            const auto id = entry->gui->getId();
            if (!m_drawnNodeIds.count(id.Get()) ||
                (!ed::IsNodeSelected(id) && ed::GetHoveredNode() != id)) continue;
            auto* source = entry->source.source();
            auto* endpoint = dataViewEndpoint(source);
            auto* original = dataViewSourceContext(source);
            if (!endpoint || !original) continue;
            BaseSocket* target = nullptr;
            if (auto* boundary = dataViewReferenceBoundary(original, entry->context)) {
                auto* proxy = boundary->findExportedAsOutput(endpoint);
                core::InternalDataOwner* pinOwner = proxy;
                if (proxy && proxy->getMultiplex()) pinOwner = proxy->getMultiplex();
                auto* gui = NodeEditor::toPinGui<BaseExternalNodePin>(pinOwner);
                if (gui) {
                    if (hasDrawnPin(gui->getExternalSocket()->getId()))
                        target = gui->getExternalSocket();
                    else if (hasDrawnPin(gui->getInternalSocket()->getId()))
                        target = gui->getInternalSocket();
                }
            } else if (original == entry->context) {
                auto* gui = NodeEditor::toPinGui(endpoint);
                if (gui)
                    for (auto* socket : gui->output_sockets())
                        if (socket && hasDrawnPin(socket->getId())) {
                            target = socket;
                            break;
                        }
            }
            ImVec2 pivot{};
            if (!target || !ed::GetPinPivot(target->getId(), &pivot)) continue;
            const ImVec2 position = ed::GetNodePosition(id);
            const ImVec2 size = ed::GetNodeSize(id);
            const ImVec2 topCenter(position.x + size.x * 0.5f, position.y);
            const ImVec2 start = ed::CanvasToScreen(topCenter);
            const ImVec2 end = ed::CanvasToScreen(pivot);
            const ImVec2 delta = end - start;
            const float length = std::sqrt(delta.x * delta.x + delta.y * delta.y);
            if (length < 1.0f) continue;
            auto* draw = ImGui::GetWindowDrawList();
            const ImU32 color = IM_COL32(110, 210, 200, 210);
            // Dashed guide distinguishes a reference from an actual data cable.
            for (float x = 0.0f; x < length; x += 10.0f) {
                const float stop = std::min(length, x + 6.0f);
                draw->AddLine(start + delta * (x / length),
                              start + delta * (stop / length), color, 1.5f);
            }
            draw->AddCircleFilled(end, 3.0f, color);
        }
    }

    // Keep the independent presentation position in sync with native dragging.
    void syncDataViewPositions() {
        if (m_projection == GraphProjection::TaskFlow) return;
        for (const auto& entry : m_dataViews) {
            if (!entry || entry->context != m_context_view) continue;
            const ed::NodeId id = entry->gui ? entry->gui->getId()
                                             : ed::NodeId::Invalid;
            if (!m_drawnNodeIds.count(id.Get())) continue;
            const ImVec2 actual = ed::GetNodePosition(id);
            entry->position = Vec2d(actual.x, actual.y);
            if (entry->gui && entry->gui->getPosition() != entry->position)
                entry->gui->setPosition(entry->position);
            entry->selected = ed::IsNodeSelected(id);
        }
    }

    // Optional presentation adapter for offline graph tools. The normal editor
    // keeps its native frame and links when no adapter is installed.
    std::function<bool(EditorFrameGraph&)> presentationAdapter;
    std::function<bool(ed::LinkId,bool)> presentationLinkDeletion;
    std::function<void(BaseNodeViewer*)> presentationLinks;
    bool presentationAdapted = false;

    inline void showLinks() {
        if (presentationAdapted && presentationLinks) { presentationLinks(this); return; }
        auto & m_links = NodeEditor::getContext()->m_links;

        //Then we ask all nodes to render their links (including nodes that are not in context or grouped
        //If a link is connected to a pin that hass not been rendered at the previous step
        //node editor will not crash, it will simply not render the link which is what we want
        for (auto l : m_links) {
            if (! m_user_delete_link.count(l))
                if (FrameLink* frameLink = m_frameGraph.findLink(l)) {
                    auto* realInput = l->getInputSocket();
                    auto* realOutput = l->getOutputSocket();
                    DataViewSocket* shownInput =
                        preferredDataViewSocket(realInput, realOutput, true);
                    DataViewSocket* shownOutput =
                        preferredDataViewSocket(realOutput, realInput, false);
                    if (shownInput || shownOutput) {
                        BaseSocket* input = shownInput ? static_cast<BaseSocket*>(shownInput) : realInput;
                        BaseSocket* output = shownOutput ? static_cast<BaseSocket*>(shownOutput) : realOutput;
                        if (input && output && input != output &&
                            hasDrawnPin(input->getId()) && hasDrawnPin(output->getId())) {
                            if (registerLinkId(l->getId()))
                                ed::Link(l->getId(), input->getId(), output->getId(),
                                         ImVec4(0.69f, 0.84f, 0.94f, 0.95f), 1.7f);
                            continue;
                        }
                    }
                    frameLink->draw(this);
                }
        }

        if (m_projection != GraphProjection::TaskFlow)
            m_frameGraph.drawPresentationLinks(this);

        if (m_projection == GraphProjection::TaskFlow)
            m_frameGraph.drawInternalSignalLinks(this);
    }

    void draw(MainWindow * mw) override {
        if (m_splitPane) {
            drawGraphViews(mw);
            return;
        }

        const bool panelVisible = d_execution_panel_visible.getValue();
        updateTaskTimelineActivation();

        const float available = ImGui::GetContentRegionAvail().x;
        const float strip = panelVisible ? 0.0f : 30.0f;
        const float minGraph = std::min(300.0f, available * 0.5f);
        float panelWidth = panelVisible
            ? std::clamp(static_cast<float>(d_execution_panel_width.getValue()),
                         std::min(190.0f, available * 0.35f),
                         std::max(190.0f, available - minGraph - 8.0f))
            : strip;
        float graphWidth = std::max(0.0f, available - panelWidth - (panelVisible ? 12.0f : 4.0f));

        ImGui::BeginChild("TaskTimelineGraph", ImVec2(graphWidth, 0), false,
                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        drawGraphViews(mw);
        ImGui::EndChild();

        ImGui::SameLine(0.0f, 4.0f);
        if (panelVisible) {
            float left = graphWidth;
            float right = panelWidth;
            if (Splitter("##TaskTimelineSplitter", true, 4.0f, &left, &right,
                         minGraph, std::min(190.0f, available * 0.35f)))
                d_execution_panel_width.setValue(right);
            ImGui::SameLine(0.0f, 4.0f);
        }
        ImGui::BeginChild("TaskTimelinePane", ImVec2(panelWidth, 0), true);
        if (ImGui::ArrowButton("##ToggleTaskTimeline", panelVisible ? ImGuiDir_Right : ImGuiDir_Left))
            d_execution_panel_visible.setValue(!panelVisible);
        updateTaskTimelineActivation();
        if (panelVisible) {
            ImGui::SameLine();
            ImGui::TextUnformatted("Task timeline");
            drawTaskTimeline();
        }
        ImGui::EndChild();
    }

    void drawGraphViews(MainWindow * mw) {
        if (m_splitPane) {
            drawCanvas(mw, m_projection);
            return;
        }

        const bool dataOnly = d_data_view.getValue();
        const bool signalOnly = d_signal_view.getValue();

        // Four explicit modes from two checkboxes:
        //   none          -> historical merged Data + Signals view
        //   Data          -> full-screen data dependency projection
        //   Signals       -> full-screen signal/task projection
        //   Data+Signals  -> independent split canvases
        if (!dataOnly && !signalOnly) {
            drawCanvas(mw, GraphProjection::Mixed);
            return;
        }
        if (dataOnly && !signalOnly) {
            drawCanvas(mw, GraphProjection::DataFlow);
            return;
        }
        if (!dataOnly && signalOnly) {
            drawCanvas(mw, GraphProjection::TaskFlow);
            return;
        }

        if (!m_signalSplitView) return;
        if (m_signalSplitView->getContext() != m_context_view)
            m_signalSplitView->setContext(m_context_view);
        if (m_signalSplitView->m_opened_frame != m_opened_frame) {
            m_signalSplitView->m_opened_frame = m_opened_frame;
            m_signalSplitView->m_frameNavigation = m_frameNavigation;
            m_signalSplitView->m_change_context = true;
        }
        m_signalSplitView->d_show_external.setValue(d_show_external.getValue());
        m_signalSplitView->d_show_internal_signals.setValue(d_show_internal_signals.getValue());

        const float available = ImGui::GetContentRegionAvail().x;
        const float gap = 6.0f;
        const float minPane = std::min(220.0f, std::max(100.0f, (available - gap) * 0.25f));
        float ratio = static_cast<float>(std::clamp(d_split_ratio.getValue(), 0.2, 0.8));
        float leftWidth = std::clamp((available - gap) * ratio, minPane, std::max(minPane, available - gap - minPane));
        float rightWidth = std::max(minPane, available - gap - leftWidth);

        // The split is deliberately visually flat: the only visible controls
        // remain in the historical NodeView menu.  These children exist solely
        // to give the two canvases independent clipping/input regions and IDs.
        // In particular, do not add borders/headers here: doing so creates a
        // stack of nested "panes" around the real editor.
        const ImGuiWindowFlags paneFlags = ImGuiWindowFlags_NoScrollbar |
                                           ImGuiWindowFlags_NoScrollWithMouse;
        ImGui::BeginChild("DataProjectionPane", ImVec2(leftWidth, 0), false, paneFlags);
        ImGui::PushID("DataProjection");
        drawCanvas(mw, GraphProjection::DataFlow);
        ImGui::PopID();
        ImGui::EndChild();

        ImGui::SameLine(0.0f, gap);
        ImGui::BeginChild("SignalProjectionPane", ImVec2(rightWidth, 0), false, paneFlags);
        ImGui::PushID("SignalProjection");
        m_signalSplitView->drawCanvas(mw, GraphProjection::TaskFlow);
        ImGui::PopID();
        ImGui::EndChild();
    }

    struct TaskTimelineEntry {
        core::helper::AdvancedTimer::WallClock::time_point time;
        const core::BaseLocalTask* task = nullptr;
        std::string label;
        std::string thread;
        double value = 0.0;
        bool isValue = false;
    };

    std::vector<TaskTimelineEntry> readTaskTimeline() const {
        using Timer = core::helper::AdvancedTimer;
        std::vector<TaskTimelineEntry> entries;
        for (const auto& thread : Timer::getThreadInfos()) {
            const auto snapshots = Timer::getSnapshotHistory(thread.id);
            const std::size_t first = snapshots.size() > 4 ? snapshots.size() - 4 : 0;
            for (std::size_t s = first; s < snapshots.size(); ++s) {
                const auto& snapshot = snapshots[s];
                if (!snapshot) continue;
                const auto base = snapshot->capture.started_at != Timer::WallClock::time_point{}
                    ? snapshot->capture.started_at
                    : snapshot->capture.created_at -
                        std::chrono::duration_cast<Timer::WallClock::duration>(
                            std::chrono::duration<double, std::milli>(snapshot->capture.wall_ms));
                std::unordered_map<std::uint64_t, const Timer::TimelineRecord*> byId;
                for (const auto& event : snapshot->timeline) byId[event.event_id] = &event;
                for (const auto& event : snapshot->timeline) {
                    if (event.kind != Timer::TimelineRecord::Kind::Value && !event.task) continue;
                    const auto time = base + std::chrono::duration_cast<Timer::WallClock::duration>(
                        std::chrono::duration<double, std::milli>(event.start_ms));
                    if (time < m_taskTimelineOpenedAt) continue;
                    const core::BaseLocalTask* task = event.task;
                    if (!task && event.kind == Timer::TimelineRecord::Kind::Value) {
                        auto parent = event.parent_event_id;
                        while (parent) {
                            auto it = byId.find(parent);
                            if (it == byId.end()) break;
                            task = it->second->task;
                            if (task) break;
                            parent = it->second->parent_event_id;
                        }
                    }
                    entries.push_back({time, task, event.label, thread.name,
                                       event.value, event.kind == Timer::TimelineRecord::Kind::Value});
                }
            }
        }
        std::stable_sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
            return a.time < b.time;
        });
        if (entries.size() > 512) entries.erase(entries.begin(), entries.end() - 512);
        return entries;
    }

    void drawTaskTimeline() {
        if (ImGui::Checkbox("Capture tasks", &m_taskTimelineCaptureEnabled))
            updateTaskTimelineActivation();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
            ImGui::SetTooltip("Activate AdvancedTimer while this panel is visible. The frame clock below is independent.");

        const auto* current = core::helper::Scheduler::getSchedulingData(
            core::helper::Scheduler::getCurrentProcess());
        if (!current) {
            // Outside a scheduler callback, use the most recently reset clock.
            for (const auto& [key, data] : core::helper::Scheduler::getData()) {
                (void)key;
                if (!current || data.m_update_timer > current->m_update_timer) current = &data;
            }
        }
        if (current) {
            const double frameMs = std::chrono::duration<double, std::milli>(
                std::chrono::high_resolution_clock::now() - current->m_update_timer).count();
            ImGui::Text("Frame: %.3f ms", std::max(0.0, frameMs));
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Time since the latest scheduler reset: %s", current->m_name.c_str());
        } else {
            ImGui::TextDisabled("Frame: scheduler not started");
        }

        if (ImGui::Checkbox("Pause", &m_taskTimelinePaused)) {
            if (m_taskTimelinePaused) m_taskTimelineFrozen = readTaskTimeline();
            else m_taskTimelineFrozen.clear();
            updateTaskTimelineActivation();
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Clear")) {
            m_taskTimelineOpenedAt = core::helper::AdvancedTimer::WallClock::now();
            m_taskTimelineFrozen.clear();
        }
        const auto entries = m_taskTimelinePaused ? m_taskTimelineFrozen : readTaskTimeline();
        ImGui::SameLine();
        ImGui::TextDisabled("%zu events", entries.size());

        // Timer records hold identity only. Resolve it against live task
        // registrations before dereferencing or offering graph navigation.
        std::unordered_map<const core::BaseLocalTask*, core::BaseNode*> owners;
        std::function<void(core::ContainerContext*)> visit = [&](core::ContainerContext* context) {
            if (!context) return;
            for (auto* node : context->getNodes()) {
                if (auto* tasks = dynamic_cast<core::TaskContainer*>(node))
                    for (auto* task : tasks->getTasks()) owners[task] = node;
                if (auto* nested = dynamic_cast<core::ContainerContext*>(node)) visit(nested);
            }
        };
        visit(core::RootContext::getRootContext());

        ImGui::BeginChild("TaskTimelineEntries", ImVec2(0, 0), false);
        if (ImGui::TreeNodeEx("Execution order", ImGuiTreeNodeFlags_DefaultOpen)) {
            for (std::size_t i = 0; i < entries.size(); ++i) {
                const auto& entry = entries[i];
                auto owner = owners.find(entry.task);
                core::BaseNode* node = owner == owners.end() ? nullptr : owner->second;
                const double seconds = std::chrono::duration<double>(entry.time - m_taskTimelineOpenedAt).count();
                std::string label = std::to_string(i + 1) + "  +" + std::to_string(seconds) + "s  ";
                if (node) label += std::string(node->getName()) + " / ";
                label += entry.isValue ? ("valSet " + entry.label + " = " + std::to_string(entry.value)) : entry.label;
                if (ImGui::Selectable((label + "##taskTimeline" + std::to_string(i)).c_str()) && node) {
                    revealNode(node);
                    if (m_signalSplitView && d_data_view.getValue() && d_signal_view.getValue())
                        m_signalSplitView->revealNode(node);
                }
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("Thread: %s", entry.thread.c_str());
            }
            ImGui::TreePop();
        }
        ImGui::EndChild();
    }

    void setTaskTimelineActive(bool active) {
        using Timer = core::helper::AdvancedTimer;
        // Shared by all NodeView windows; the last visible viewer restores
        // the timer state that preceded the first viewer.
        static int viewers = 0;
        static bool wasActivated = false;
        if (active == m_taskTimelineActive) return;
        if (active) {
            if (viewers++ == 0) {
                wasActivated = Timer::isActivatedTimer();
                if (!wasActivated) Timer::activateTimer();
            }
            m_taskTimelineOpenedAt = Timer::WallClock::now();
        } else if (--viewers == 0 && !wasActivated) {
            Timer::desactivateTimer();
        }
        m_taskTimelineActive = active;
    }

    void updateTaskTimelineActivation() {
        setTaskTimelineActive(m_windowDisplayed && d_execution_panel_visible.getValue() &&
                              m_taskTimelineCaptureEnabled && !m_taskTimelinePaused && !m_splitPane);
    }

    void onDisplayChanged(bool displayed) override {
        m_windowDisplayed = displayed;
        updateTaskTimelineActivation();
    }

private:
    struct ProjectionPositionSnapshot {
        BaseNodeGui* gui = nullptr;
        Vec2d mergedPosition{0, 0};
        bool mergedInitialized = false;
    };

    void collectProjectionNodes(core::ContainerContext* context, std::vector<BaseNodeGui*>& result) const {
        if (!context) return;
        for (auto* node : context->getNodes()) {
            if (!node) continue;
            if (auto* gui = NodeEditor::toGui(node)) result.push_back(gui);
            if (auto* child = dynamic_cast<core::BaseNodeContext*>(node))
                collectProjectionNodes(child, result);
        }
    }

    std::vector<ProjectionPositionSnapshot> activateProjectionPositions(GraphProjection projection) {
        std::vector<ProjectionPositionSnapshot> snapshots;
        if (projection == GraphProjection::Mixed) return snapshots;
        std::vector<BaseNodeGui*> nodes;
        collectProjectionNodes(m_context_view, nodes);
        snapshots.reserve(nodes.size());
        const bool signal = projection == GraphProjection::TaskFlow;
        for (auto* gui : nodes) {
            if (!gui) continue;
            snapshots.push_back({gui, gui->p_position.getValue(), gui->p_position_initialized.getValue()});
            gui->p_position.setValue(gui->projectedPosition(signal));
            gui->p_position_initialized.setValue(gui->hasProjectedPosition(signal) || snapshots.back().mergedInitialized);
        }
        return snapshots;
    }

    void restoreProjectionPositions(GraphProjection projection,
                                    const std::vector<ProjectionPositionSnapshot>& snapshots) {
        if (projection == GraphProjection::Mixed) return;
        const bool signal = projection == GraphProjection::TaskFlow;
        std::unordered_set<BaseNodeGui*> restored;
        restored.reserve(snapshots.size());
        for (const auto& snapshot : snapshots) {
            if (!snapshot.gui) continue;
            snapshot.gui->setProjectedPosition(signal, snapshot.gui->p_position.getValue());
            snapshot.gui->p_position.setValue(snapshot.mergedPosition);
            snapshot.gui->p_position_initialized.setValue(snapshot.mergedInitialized);
            restored.insert(snapshot.gui);
        }

        // Nodes created while a split pane is active have no snapshot. Keep the
        // creation position as their merged fallback and initialize the active
        // projection to the same position.
        std::vector<BaseNodeGui*> current;
        collectProjectionNodes(m_context_view, current);
        for (auto* gui : current) {
            if (!gui || restored.count(gui)) continue;
            gui->setProjectedPosition(signal, gui->p_position.getValue());
        }
    }

    void validateDisplayedGeometry() const {
#ifndef NDEBUG
        constexpr double tolerance = 1.5;
        for (FrameNode* frame : m_frameGraph.nodes(m_projection)) {
            if (!frame || !frame->gui) continue;
            const auto id = frame->gui->getId();
            if (!m_drawnNodeIds.count(id.Get())) continue;
            // AcceptDeletedItem() immediately removes the backend editor node.
            // ASSIST intentionally keeps its model/FrameNode alive until the
            // next frame, so its backend position is no longer meaningful.
            // Continue validating every other live and drawn node normally.
            if (m_user_delete_node.count(frame->gui)) continue;
            const ImVec2 actualPosition = ed::GetNodePosition(id);
            const ImVec2 actualSize = ed::GetNodeSize(id);
            const Vec2d savedSize = frame->gui->p_size.getValue();
            const Vec2d resolvedPosition = frame->gui->get_absolute_position();
            assert(std::isfinite(actualPosition.x) && std::isfinite(actualPosition.y));
            assert(std::isfinite(actualSize.x) && std::isfinite(actualSize.y));
            // The persisted extent may intentionally include a complete tree or
            // child canvas, but it must never be smaller than what node-editor
            // actually rendered. That is the mismatch that causes save/load drift.
            if (savedSize[0] + tolerance < actualSize.x ||
                savedSize[1] + tolerance < actualSize.y) {
                std::cerr << "[NodeView geometry size] node=" << frame->title
                          << " layout=" << static_cast<int>(frame->layout)
                          << " expanded=" << frame->expanded
                          << " visualGroup=" << frame->contextCanvas
                          << " saved=(" << savedSize[0] << "," << savedSize[1] << ")"
                          << " rendered=(" << actualSize.x << "," << actualSize.y << ")"
                          << " at=(" << actualPosition.x << "," << actualPosition.y << ")\n";
            }
            // TreeLeaf rows are stretched to their parent's common column.
            // Their intrinsic persisted width intentionally does not include
            // that borrowed width (otherwise a measure/persist feedback loop
            // makes entire SOFA trees wider on every frame).
            const bool borrowedTreeColumn = frame->layout == FrameNodeLayout::TreeLeaf;
            assert(borrowedTreeColumn || savedSize[0] + tolerance >= actualSize.x);
            assert(savedSize[1] + tolerance >= actualSize.y);
            // Native drag and selection processing runs after FrameNode::draw
            // and before this diagnostic. During a mouse gesture the backend
            // can update its interactive node position before the GUI's cached
            // absolute position has been reconciled on the next frame. Require
            // equality on settled frames, when it is a persistence invariant.
            const ImGuiIO& io = ImGui::GetIO();
            if (!io.MouseDown[ImGuiMouseButton_Left] &&
                !io.MouseReleased[ImGuiMouseButton_Left]) {
                if (std::abs(resolvedPosition[0] - actualPosition.x) > tolerance ||
                    std::abs(resolvedPosition[1] - actualPosition.y) > tolerance) {
                    const Vec2d savedPosition = frame->gui->p_position.getValue();
                    std::cerr << "[NodeView geometry] id=" << id.Get()
                              << " absolute=" << resolvedPosition[0] << "," << resolvedPosition[1]
                              << " backend=" << actualPosition.x << "," << actualPosition.y
                              << " persistent=" << savedPosition[0] << "," << savedPosition[1]
                              << " mouse=" << io.MousePos.x << "," << io.MousePos.y
                              << " projection=" << static_cast<int>(m_projection) << '\n';
                }
                assert(std::abs(resolvedPosition[0] - actualPosition.x) <= tolerance);
                assert(std::abs(resolvedPosition[1] - actualPosition.y) <= tolerance);
            }
        }
#endif
    }

    void applyPendingNodeDeletes() {
        if (m_user_delete_node.empty()) return;

        // A model mutation invalidates every transient pointer captured by the
        // previous frame (resize owner, grouping target and drag history can all
        // refer to a child destroyed together with a parent group).  Drop those
        // interactions instead of trying to finish/record them after deletion.
        m_drag_before.clear();
        m_drag_active = false;
        m_ctrl_group_lift = {};
        m_ctrl_drag_moved = false;
        m_resize_gui = nullptr;
        m_tree_resize_gui = nullptr;
        m_tree_resize_active = false;
        // A delete can invalidate an elevated group before its saved NodeIds
        // are restored. Never touch those backend identities afterwards.
        m_grouping_group = nullptr;
        m_foregroundGroup = nullptr;
        m_foregroundGroupZ.clear();
        m_last_drag_pos = {0, 0};
        m_contextNodeId = {};
        m_contextPinId = {};
        m_nodePopupRequested = false;
        m_nodePopupVisible = false;
        m_pinPopupRequested = false;
        m_pinPopupVisible = false;
        if (m_tooltip) m_tooltip->del_delete_callback(this);
        m_tooltip = nullptr;
        m_tooltip_priority = -1;
        m_draw_tool_tip = {};
        m_history.clear();
        m_history_cursor = 0;
        // A parent deletion can destroy selected presentation children as a
        // side effect.  Clearing the whole editor selection before mutating the
        // model prevents stale pointer-valued NodeIds from reaching Navigation
        // or context-menu code on the next frame.
        ed::ClearSelection();

        auto pending = std::move(m_user_delete_node);
        m_user_delete_node.clear();
        for (NodeActionGui* actiongui : pending) {
            // Deleting a parent may also destroy another queued child.  The
            // membership check compares pointer identities only and therefore
            // safely skips entries that disappeared as a side effect.
            if (!isKnownNodeActionGui(actiongui)) continue;
            ed::DeselectNode(actiongui->getId());
            actiongui->deleteNode();
        }
    }

    // The editor holds a non-owning context pointer. A SofaRoot can be
    // deleted while its context is open; never dereference that stale pointer
    // from the following build(), even if the backend still selects its ID.
    bool contextIsAlive(core::ContainerContext* target) const {
        if (!target) return false;
        auto* root = core::RootContext::getRootContext();
        if (target == root) return true;
        std::unordered_set<core::ContainerContext*> seen;
        std::vector<core::ContainerContext*> work{root};
        if (m_ownedNavigationRoot) {
            if (target == m_ownedNavigationRoot.get()) return true;
            work.push_back(m_ownedNavigationRoot.get());
        }
        while (!work.empty()) {
            auto* context = work.back();
            work.pop_back();
            if (!context || !seen.insert(context).second) continue;
            for (auto* node : context->getNodes()) {
                auto* nested = dynamic_cast<core::BaseNodeContext*>(node);
                if (!nested) continue;
                if (static_cast<core::ContainerContext*>(nested) == target)
                    return true;
                work.push_back(nested);
            }
        }
        return false;
    }

    void drawCanvas(MainWindow * mw, GraphProjection projection) {
        m_navigationChangedThisFrame = false;
        const GraphProjection previousProjection = m_projection;
        m_projection = projection;

        // Deletions are deliberately applied before *any* frame snapshot/build.
        // Links go first because deleting a node may destroy its LinkGui
        // endpoints.  Projection snapshots must come afterwards as they retain
        // BaseNodeGui pointers until restoreProjectionPositions() at frame end.
        ed::SetCurrentEditor(m_Editor);
        auto links_to_delete = m_user_delete_link;
        for (auto l : links_to_delete) {
            if (l) l->disconnect();
        }
        m_user_delete_link.clear();
        applyPendingNodeDeletes();
        if (!contextIsAlive(m_context_view)) {
            // Important: do not call setContext() here. That would read the
            // deleted context through rememberContextView()/cameraKey().
            m_context_view = core::RootContext::getRootContext();
            m_opened_frame = nullptr;
            m_frameNavigation.clear();
            m_pending_reveal_node = nullptr;
            m_visibleLinkBounds.clear();
            m_change_context = true;
            m_navigationChangedThisFrame = true;
            ed::SetCurrentEditor(m_Editor);
            ed::ClearSelection();
        }
        NodeEditor::setActiveFrameGraph(nullptr);
        processPendingNodeCreation();
        processPendingGroupCreation();
        processPendingDataViewCreation();
        auto projectionSnapshots = activateProjectionPositions(projection);

        if (m_tooltip) m_tooltip->del_delete_callback(this);
        m_tooltip = NULL;
        m_tooltip_priority = -1;
        m_draw_tool_tip = {};

        // Projection must be active before frame construction: pin ordering
        // uses the projection-specific remote-pivot cache while finalizePins()
        // runs inside build().
        NodeEditor::setActiveProjection(m_projection);
        NodeEditor::setActiveViewer(this);
        m_frameGraph.build(m_context_view, m_opened_frame);
        if (m_opened_frame && !m_frameGraph.focusResolved()) {
            // Target was deleted or detached from this context. Never
            // dereference the stale GUI identity or keep an empty editor.
            m_opened_frame = nullptr;
            m_frameNavigation.clear();
            m_frameGraph.build(m_context_view);
        }
        NodeEditor::setActiveFrameGraph(&m_frameGraph);

        ImGui::BeginChild("NodeView");

        ed::SetCurrentEditor(m_Editor);
        m_menu.update();

        float width = d_menu_width.getValue();
        const float availableWidth = ImGui::GetContentRegionAvail().x;
        float rightPaneWidth = availableWidth-width;

        if (d_menu_visible.getValue() && width>=MINIMUM_SPLITTER_WIDTH) {
            if (Splitter("##Splitter", true, 4.0f, &width, &rightPaneWidth, MINIMUM_SPLITTER_WIDTH, MINIMUM_SPLITTER_WIDTH)) {
                d_menu_width.setValue(width);
            }

            ImGui::BeginChild("MenuNodeViewSelection", ImVec2(width, 0), false);
            if (!m_splitPane) {
                bool dataProjection = d_data_view.getValue();
                bool signalProjection = d_signal_view.getValue();
                if (ImGui::Checkbox("Data", &dataProjection))
                    d_data_view.setValue(dataProjection);
                ImGui::SameLine();
                if (ImGui::Checkbox("Signals", &signalProjection))
                    d_signal_view.setValue(signalProjection);

                ImGui::SameLine();
                if (!dataProjection && !signalProjection) ImGui::TextDisabled("Merged");
                else if (dataProjection && signalProjection) ImGui::TextDisabled("Split");
                else ImGui::TextDisabled("Fullscreen");

                if (dataProjection && signalProjection) {
                    float ratio = static_cast<float>(d_split_ratio.getValue());
                    ImGui::SetNextItemWidth(-1.0f);
                    if (ImGui::SliderFloat("##SplitRatio", &ratio, 0.25f, 0.75f, "Data %.0f%%"))
                        d_split_ratio.setValue(ratio);
                }

                if (signalProjection) {
                    bool showInternal = d_show_internal_signals.getValue();
                    if (ImGui::Checkbox("All internal signals", &showInternal))
                        d_show_internal_signals.setValue(showInternal);
                    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
                        ImGui::SetTooltip("Off: only signals with installed listeners.\nOn: include inactive internal signals for diagnostics.");
                }
                ImGui::Separator();
            }
            if (m_menu.showMenu(this))
                d_menu_visible.setValue(false);
            ImGui::EndChild();

            ImGui::SameLine();
        } else if (!d_menu_visible.getValue() && !m_splitPane) {
            const float collapsedWidth = ImGui::GetFrameHeight();
            ImGui::BeginChild("MenuNodeViewSelectionCollapsed",
                              ImVec2(collapsedWidth, 0), false,
                              ImGuiWindowFlags_NoScrollbar |
                              ImGuiWindowFlags_NoScrollWithMouse);
            if (ImGui::ArrowButton("##ShowNodeEditorMenu", ImGuiDir_Right))
                d_menu_visible.setValue(true);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
                ImGui::SetTooltip("Show node editor controls");
            ImGui::EndChild();
            ImGui::SameLine();
            rightPaneWidth = std::max(
                1.0f, availableWidth - collapsedWidth - ImGui::GetStyle().ItemSpacing.x);
        } else {
            rightPaneWidth = availableWidth;
        }

        // Keep a dedicated right-pane host beside the left menu. The tab bar
        // and the canvas must be siblings inside this host: if the right-pane
        // child is opened only after preDraw(), ImGui places the tabs at the
        // current parent cursor (after the full-height left child), and the
        // canvas drops below the menu instead of occupying the right column.
        ImGui::BeginChild("NodeViewRightPane", ImVec2(rightPaneWidth, 0.0f), false,
                          ImGuiWindowFlags_NoScrollbar |
                          ImGuiWindowFlags_NoScrollWithMouse);

        // Context tabs and breadcrumbs are fixed at the top of this host. Only
        // the canvas child below them is allowed to scroll.
        auto posTab = ImGui::GetCursorPos();
        m_menu.preDraw(this);
        // Navigation tabs may change the context after the first build.
        // Resolve the new graph immediately instead of drawing a stale SOFA
        // subframe and letting its old selection reopen it next frame.
        if (m_navigationChangedThisFrame) {
            m_frameGraph.build(m_context_view, m_opened_frame);
            NodeEditor::setActiveFrameGraph(&m_frameGraph);
        }

        presentationAdapted = presentationAdapter && presentationAdapter(m_frameGraph);
        prepareDataViewFrames();

        ImGui::BeginChild("NodeEditorCanvas", ImVec2(-1.0f, 0.0f), false,
                          ImGuiWindowFlags_NoScrollbar);
        const auto posNow = ImGui::GetCursorPos();
        ed::Begin("Node editor");
        applySavedContextViewOnEnter();
        beginDrawFrame();
        // BeginCreate()/QueryNewLink() runs after node submission. Preserve
        // the actual source pin through the whole mouse-down gesture, rather
        // than expanding every node on the initial click. The latter moves
        // hidden pin hitboxes under the cursor and selects the wrong source.
        if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
            m_connectionDragSource = ed::PinId::Invalid;
        else if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            m_connectionDragSource = ed::GetHoveredPin();
        m_frameGraph.setConnectionGestureSource(m_connectionDragSource);
        prepareFloatingGroupPreview();
        showNodes();
        fitUnvisitedContextAfterNodes();
        processPendingReveal();

        if (d_show_external.getValue()) {
            // When a context is opened as the canvas root, it is no longer
            // m_contextGraph's contextNode: build() promotes the focused frame
            // to the logical boundary and exposes it through focusedFrame().
            // Always draw boundary anchors for the context actually being
            // displayed, both at the workspace root and inside nested contexts.
            const FrameNode* boundaryNode = m_opened_frame
                ? m_frameGraph.focusedFrame()
                : m_frameGraph.contextNode();
            if (boundaryNode) {
                const auto viewRect =
                    reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(
                        ed::GetCurrentEditor())->GetRect();
                ImVec2 corner = viewRect.GetTL() + ImVec2{15, 15};
                boundaryNode->drawBoundaryAnchors(this, corner, true);
                corner = viewRect.GetTR() + ImVec2{-30 - 24.f, 15};
                boundaryNode->drawBoundaryAnchors(this, corner, false);
            }
        }

        drawDataViewNodes();
        showLinks();
        // Snapshot actual backend acceptance, not just registration attempts.
        // Disabled by default to avoid an extra scan in production frames.
        if (m_frameDiagnosticsEnabled) {
            auto& stats = m_frameRenderStats;
            ++stats.frame;
            stats.modelLinks = m_frameGraph.links(m_projection).size();
            stats.submittedNodes = m_drawnNodeIds.size();
            stats.submittedPins = m_drawnPinIds.size();
            stats.submittedLinks = m_drawnLinkIds.size();
            stats.activeModelLinks = NodeEditor::getContext()->m_links.size();
            stats.culledRootNodes = m_culledRootCount;
            stats.selectedObjects = static_cast<std::size_t>(ed::GetSelectedObjectCount());
            stats.acceptedLinks = 0;
            stats.acceptedLinkIds.clear();
            stats.oneEndpointOutside = 0;
            stats.bothEndpointsOutside = 0;
            stats.zoom = ed::GetCurrentZoom();
            const ImRect viewport = ed::GetCurrentEditor()->GetViewRect();
            for (auto id : m_drawnLinkIds) {
                ImVec2 a{}, b{};
                if (!ed::GetLinkEndpoints(ed::LinkId(id), &a, &b)) continue;
                ++stats.acceptedLinks;
                stats.acceptedLinkIds.push_back(id);
                const int outside = static_cast<int>(!viewport.Contains(a))
                                  + static_cast<int>(!viewport.Contains(b));
                if (outside == 1) ++stats.oneEndpointOutside;
                if (outside == 2) ++stats.bothEndpointsOutside;
            }
            std::sort(stats.acceptedLinkIds.begin(), stats.acceptedLinkIds.end());
            stats.sofaProxyModelLinks = 0;
            stats.sofaProxyAcceptedLinks = 0;
            stats.sofaBoundaryModelLinks = 0;
            stats.sofaBoundaryAcceptedLinks = 0;
            // These counts describe the resolved, per-frame visual routing,
            // not whether a node merely happens to be of type SofaRoot.
            for (const FrameLink* link : m_frameGraph.links(m_projection)) {
                if (!link || !link->gui) continue;
                const SofaResolvedLinkRoute route = m_frameGraph.resolveSofaLinkRoute(*link);
                const bool usesProxy = route.input.visibleNode || route.output.visibleNode
                    || route.input.inputSocket || route.input.outputSocket
                    || route.output.inputSocket || route.output.outputSocket;
                if (!usesProxy && !route.crossesSofaProxyBoundary) continue;
                const auto id = static_cast<std::uintptr_t>(link->gui->getId().Get());
                const bool accepted = std::binary_search(
                    stats.acceptedLinkIds.begin(), stats.acceptedLinkIds.end(), id);
                if (usesProxy) {
                    ++stats.sofaProxyModelLinks;
                    if (accepted) ++stats.sofaProxyAcceptedLinks;
                }
                if (route.crossesSofaProxyBoundary) {
                    ++stats.sofaBoundaryModelLinks;
                    if (accepted) ++stats.sofaBoundaryAcceptedLinks;
                }
            }
        }
        restoreContextSelection();
        captureLinkVisibilityBounds();

        // Capture only after ordinary pins, boundary/export pins and links have
        // all been submitted. The next frame then sorts against exactly the Y
        // coordinates that were visible to the user in this projection.
        m_frameGraph.captureRenderedPinGeometry();

        // Widgets/previews are rendered after node geometry, as overlays inside
        // the editor child. They are therefore visible in front of node bodies
        // but completely excluded from node size measurement.
        if (m_show_widget) showWidgets(posNow.y - posTab.y);

        // Resolve hover/click/drag/create against the geometry rendered above,
        // before context menus and connection logic consume those events.
        // The ImGui popup owns left-clicks until it has completely closed.
        // Do not run the canvas interaction pass first: it can capture focus
        // and dismiss Add Component before ImGui::MenuItem sees the click.
        const bool editorPopupOwnsInput =
            m_creationPopupRequested || m_creationPopupVisible ||
            m_nodePopupRequested || m_nodePopupVisible ||
            m_nodeRenamePopupRequested || m_nodeRenamePopupVisible ||
            m_pinPopupRequested || m_pinPopupVisible;
        if (editorPopupOwnsInput) {
            // End() otherwise runs the backend interaction pass implicitly
            // when the editor menu is visible. Consume that pass in blocked
            // mode so clicks on menus/submenus don't select or drag nodes.
            ed::BlockInteractionsForCurrentFrame();
            ed::ProcessInteractions();
        } else {
            prepareLocalNodeDragBeforeInteractions();
            ed::ProcessInteractions();
            preferLocalNodeSelectionAfterInteractions();
            refreshHoverTooltip();

            actionPinMenu(mw);
            actionNodeMenu(mw);
            actionContextMenu();
            actionDoubleClick(mw);

            mouseClickPorts();
            menuDelete();
        }

        // Resolve against the current frame's hover/selection.
        syncDataViewPositions();
        drawDataViewReferences();
        m_menu.drawInNodeED(this);

        // AutoLayout::drawDebug(m_context_view);
        // Flush any absolute cursor placement left by node/proxy overlays before
        // Dear ImGui closes the editor child.  A zero-size item is enough to
        // commit the cursor without changing the visible layout.
        ImGui::Dummy(ImVec2(0, 0));
        ed::End();
        // ImGui popup outside the node-editor canvas input and transform.
        drawCreatePopup();
        drawNodePopup();
        drawNodeRenamePopup();
        drawPinPopup();

        if (d_show_external.getValue()) {
            // Match the anchor pass above. In a nested view, contextNode() is
            // either absent or represents the parent; focusedFrame() is the
            // frame whose proxy/multiplexer lists define this canvas boundary.
            const FrameNode* boundaryNode = m_opened_frame
                ? m_frameGraph.focusedFrame()
                : m_frameGraph.contextNode();
            if (boundaryNode) {
                const auto viewRect =
                    reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(
                        ed::GetCurrentEditor())->GetRect();
                ImVec2 corner = viewRect.GetTL() + ImVec2{15, 15};
                boundaryNode->drawBoundaryIcons(this, corner, true);
                corner = viewRect.GetTR() + ImVec2{-30 - 24.f, 15};
                boundaryNode->drawBoundaryIcons(this, corner, false);
            }
        }

        m_menu.postDraw(this);

        // Tree rows are laid out again every frame, so native top/bottom group
        // resizing fights the layout's SetNodePosition(). Handle vertical tree
        // resizing ourselves from a stable mouse-down reference instead.
        // Post-draw drag/resize handlers must also ignore a popup click,
        // including the frame when the popup is dismissed.
        if (!editorPopupOwnsInput &&
            !m_creationPopupVisible && !m_nodePopupVisible &&
            !m_nodeRenamePopupVisible && !m_pinPopupVisible) {
            const bool treeResizeHandled = processTreeResize();
            if (!treeResizeHandled)
                processActions();
        }
        validateDisplayedGeometry();
        handleViewResetPosition();

        ImGui::EndChild(); // scrollable node-editor canvas
        ImGui::EndChild(); // fixed right-pane host (tabs + canvas)
        ImGui::EndChild(); // complete NodeView panel

        // All canvas tooltip paths (native pins, task rows, proxies, bodies)
        // share one final dwell gate. A different pin of the same owner must
        // start a fresh delay; do not inherit ImGui's previous hover timer.
        const bool tooltipReady = m_tooltipHover.ready(
            reinterpret_cast<std::uintptr_t>(m_tooltip),
            ed::GetHoveredPin() ? ed::GetHoveredPin().Get() : ed::GetHoveredNode().Get(),
            ImGui::GetFrameCount(), ImGui::GetTime());
        if (m_tooltip && tooltipReady && !ImGui::IsMouseDown(ImGuiMouseButton_Left)
            && !ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            const ImVec2 mouse = ImGui::GetMousePos();
            ImVec2 drawPos = mouse + ImVec2(16.0f, 16.0f);
            ImVec2 pivot(0.0f, 0.0f);
            if (viewport) {
                const ImVec2 workMin = viewport->WorkPos + ImVec2(4.0f, 4.0f);
                const ImVec2 workMax = viewport->WorkPos + viewport->WorkSize
                                     - ImVec2(4.0f, 4.0f);
                const ImVec2 workCenter = viewport->WorkPos + viewport->WorkSize * 0.5f;

                // A tooltip anchored on the right/bottom half of the viewport
                // must grow back towards the cursor. Merely clamping the anchor
                // left/top still let proxy diagnostics extend beyond the right
                // edge, precisely where output proxies are normally hovered.
                if (mouse.x > workCenter.x) {
                    drawPos.x = mouse.x - 16.0f;
                    pivot.x = 1.0f;
                }
                if (mouse.y > workCenter.y) {
                    drawPos.y = mouse.y - 16.0f;
                    pivot.y = 1.0f;
                }
                drawPos.x = std::clamp(drawPos.x, workMin.x, workMax.x);
                drawPos.y = std::clamp(drawPos.y, workMin.y, workMax.y);
                ImGui::SetNextWindowSizeConstraints(
                    ImVec2(0.0f, 0.0f),
                    ImVec2(std::max(240.0f, std::min(640.0f, viewport->WorkSize.x - 24.0f)),
                           std::max(160.0f, std::min(viewport->WorkSize.y * 0.85f,
                                                     viewport->WorkSize.y - 24.0f))));
            }
            ImGui::SetNextWindowPos(drawPos, ImGuiCond_Always, pivot);
            ImGui::BeginTooltip();
            m_draw_tool_tip();
            ImGui::EndTooltip();
        }

        NodeEditor::setActiveFrameGraph(nullptr);
        NodeEditor::setActiveViewer(nullptr);
        NodeEditor::setActiveProjection(GraphProjection::Mixed);
        restoreProjectionPositions(projection, projectionSnapshots);
        m_projection = previousProjection;


    }

public:
    void processPendingReveal() {
        if (!m_pending_reveal_node) return;

        // Navigation is allowed to switch projection as well as context.  The
        // menu is shared by Data/Signals modes, so selecting a task-only node
        // while the Data projection is active should move to Signals instead
        // of silently selecting an object that cannot be drawn.
        if (FrameNode* frame = m_frameGraph.findNode(m_pending_reveal_node)) {
            if (!EditorFrameGraph::accepts(m_projection, frame->domain)) {
                if (hasDomain(frame->domain, GraphDomain::Data)) {
                    d_data_view.setValue(true);
                    d_signal_view.setValue(false);
                } else if (hasDomain(frame->domain, GraphDomain::Task)) {
                    d_data_view.setValue(false);
                    d_signal_view.setValue(true);
                } else {
                    d_data_view.setValue(false);
                    d_signal_view.setValue(false);
                }
                return; // next frame is rebuilt in the projection that can show it
            }
        }

        BaseNodeGui* gui = NodeEditor::findResolvedGui(m_pending_reveal_node);
        if (!gui) gui = NodeEditor::toGui(m_pending_reveal_node);
        if (!gui) return;
        const ed::NodeId id = gui->getId();
        if (!id || !m_drawnNodeIds.count(id.Get())) return;
        const float currentZoom = ed::GetCurrentZoom();
        ed::ClearSelection();
        ed::SelectNode(id);
        const ImVec2 nodePosition = ed::GetNodePosition(id);
        const ImVec2 nodeSize = ed::GetNodeSize(id);
        const ImVec2 nodeCenter{
            nodePosition.x + nodeSize.x * 0.5f,
            nodePosition.y + nodeSize.y * 0.5f
        };
        ed::SetCurrentView(nodeCenter, currentZoom);
        m_pending_reveal_node = nullptr;
        m_change_context = false;
        rememberContextView(m_context_view);
    }

    struct ContextCameraState {
        ImVec2 center{0, 0};
        float zoom = 1.0f;
    };

    struct ContextSelectionState {
        std::vector<ed::NodeId> nodes;
        std::vector<ed::LinkId> links;
    };

    // Persist selection separately for every opened context / SOFA subframe.
    // The canvas backend is shared when switching tabs, so its selection
    // otherwise leaks into or disappears from the next context.
    void rememberContextSelection() {
        if (!m_Editor || !m_context_view) return;
        ed::SetCurrentEditor(m_Editor);
        ContextSelectionState selection;
        const int count = ed::GetSelectedObjectCount();
        if (count > 0) {
            selection.nodes.resize(count);
            const int nodeCount = ed::GetSelectedNodes(selection.nodes.data(), count);
            selection.nodes.resize(std::max(0, nodeCount));
            selection.links.resize(count);
            const int linkCount = ed::GetSelectedLinks(selection.links.data(), count);
            selection.links.resize(std::max(0, linkCount));
        }
        m_context_selections[cameraKey(m_context_view)] = std::move(selection);
    }

    void restoreContextSelection() {
        if (!m_selectionRestorePending) return;
        m_selectionRestorePending = false;
        if (!m_context_view) return;
        const auto found = m_context_selections.find(cameraKey(m_context_view));
        if (found == m_context_selections.end()) return;
        ed::SetCurrentEditor(m_Editor);
        // Snapshot IDs are non-owning. Only restore objects actually submitted
        // in the current scene, never an ID belonging to a deleted SOFA node.
        for (ed::NodeId id : found->second.nodes)
            if (id && m_drawnNodeIds.count(id.Get()))
                ed::SelectNode(id, true);
        for (ed::LinkId id : found->second.links)
            if (id && m_drawnLinkIds.count(id.Get()))
                ed::SelectLink(id, true);
    }

    const void* cameraKey(core::ContainerContext* context) const {
        if (context == m_context_view && m_opened_frame)
            return static_cast<const void*>(m_opened_frame);
        return static_cast<const void*>(context);
    }

    void rememberContextView(core::ContainerContext* context) {
        if (!context || !m_Editor) return;
        ed::SetCurrentEditor(m_Editor);
        const ImRect view = ed::GetCurrentViewRect();
        if (view.GetWidth() <= 0.0f || view.GetHeight() <= 0.0f) return;
        m_context_camera[cameraKey(context)] = {view.GetCenter(), ed::GetCurrentZoom()};
    }

    void applySavedContextViewOnEnter() {
        if (!m_change_context || !m_context_view) return;
        auto it = m_context_camera.find(cameraKey(m_context_view));
        if (it == m_context_camera.end()) return; // first visit: fit after nodes exist
        ed::SetCurrentView(it->second.center, it->second.zoom);
        m_change_context = false;
    }

    void fitUnvisitedContextAfterNodes() {
        if (!m_change_context || !m_context_view) return;
        // No saved camera means this is the first visit. Fit only the live nodes
        // of this context now that their exact rectangles have been submitted.
        ed::NavigateToContent(0.1f);
        m_change_context = false;
        rememberContextView(m_context_view);
    }

    void handleViewResetPosition() {
        if (m_reset_view_later==1) {
            const ImRect saved = d_viewLocation.getValue();
            if (saved.GetWidth() > 0.0f && saved.GetHeight() > 0.0f)
                reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->NavigateTo(saved, true, 0.0f);
        }

        if (m_reset_view_later>0)
            m_reset_view_later--;

        if (m_fit_all_requested) {
            ed::NavigateToContent(0.1f);
            m_fit_all_requested = false;
        }

        // Persist the camera only for the context that was actually rendered
        // this frame. A double-click/menu action can switch m_context_view after
        // showNodes(); in that case m_change_context stays true until next frame
        // and we must not accidentally store the old camera under the new key.
        if (!m_change_context) rememberContextView(m_context_view);
    }

    NodeActionGui* findNodeActionGui(ed::NodeId id) const {
        if (!m_context_view || !id) return nullptr;

        std::vector<core::ContainerContext*> pending{m_context_view};
        std::unordered_set<core::ContainerContext*> visited;

        while (!pending.empty()) {
            core::ContainerContext* context = pending.back();
            pending.pop_back();
            if (!context || !visited.insert(context).second) continue;

            for (auto* node : context->getNodes()) {
                if (!node) continue;

                if (auto* gui = NodeEditor::toGui(node)) {
                    if (gui->getId() == id) return gui;
                }

                if (auto* childContext = dynamic_cast<core::BaseNodeContext*>(node))
                    pending.push_back(childContext);
            }
        }

        return nullptr;
    }

    bool isKnownNodeActionGui(const NodeActionGui* candidate) const {
        if (!candidate || !m_context_view) return false;

        std::vector<core::ContainerContext*> pending{m_context_view};
        std::unordered_set<core::ContainerContext*> visited;

        while (!pending.empty()) {
            core::ContainerContext* context = pending.back();
            pending.pop_back();
            if (!context || !visited.insert(context).second) continue;

            for (auto* node : context->getNodes()) {
                if (!node) continue;

                if (NodeEditor::toGui(node) == candidate) return true;

                if (auto* childContext = dynamic_cast<core::BaseNodeContext*>(node))
                    pending.push_back(childContext);
            }
        }

        return false;
    }

    bool isTreeFrame(const FrameNode* frame) const {
        if (!frame) return false;

        // Detached tree branches are rendered later at their persistent
        // standalone canvas position by drawDetachedItems(). They therefore
        // interact like ordinary free-positioned nodes, not like tree rows.
        if (frame->detached)
            return false;

        // A context canvas is an interaction/layout boundary. Its children are
        // free-positioned canvas nodes and must keep the canvas' native
        // drag/resize behavior even when the context itself lives somewhere
        // below a TreeRoot/TreeBranch. Without this boundary test, every node
        // below a child-rectangle canvas is incorrectly classified as a tree row
        // just because a tree exists higher in the resolved hierarchy.
        for (const FrameNode* current = frame->parent; current; current = current->parent) {
            if (current->contextCanvas)
                return false;
        }

        // Outside a child canvas, inherited tree membership is intentional:
        // ordinary leaves do not necessarily carry TreeBranch themselves, but
        // they are still positioned by drawTreeItem() when an ancestor is a tree.
        for (const FrameNode* current = frame; current; current = current->parent) {
            if (current->layout == FrameNodeLayout::TreeRoot ||
                current->layout == FrameNodeLayout::TreeBranch)
                return true;
        }
        return false;
    }

    bool isTreeGui(const BaseNodeGui* gui) const {
        if (!gui) return false;
        for (FrameNode* frame : m_frameGraph.nodes(m_projection))
            if (frame && frame->gui == gui && isTreeFrame(frame))
                return true;
        return false;
    }

    const FrameNode* findFrameNodeById(ed::NodeId id) const {
        if (!id) return nullptr;

        // Model-backed records live in m_frameGraph.nodes(), but SOFA can add
        // presentation-only children through FrameNode::addChild(). Those child
        // records are only reachable recursively from the visible roots.
        std::function<const FrameNode*(const FrameNode*)> findRecursive;
        findRecursive = [&](const FrameNode* frame) -> const FrameNode* {
            if (!frame) return nullptr;

            const ed::NodeId frameNodeId = frame->frameId
                                               ? frame->frameId
                                               : (frame->gui ? frame->gui->getId() : ed::NodeId::Invalid);
            // Attached SOFA tree branches use an inert placeholder NodeId
            // rather than the persistent SofaNodeRefGui Id. Its actionGui
            // handles Attach/Detach and must resolve through this frame.
            if (frameNodeId == id || (frame->placeholderId && frame->placeholderId == id))
                return frame;

            for (const FrameNode* child : frame->children)
                if (const FrameNode* found = findRecursive(child))
                    return found;
            return nullptr;
        };

        for (const FrameNode* root : m_frameGraph.roots())
            if (const FrameNode* found = findRecursive(root))
                return found;
        for (const auto& frame : m_dataViewFrames) {
            if (!frame || !frame->gui) continue;
            const ed::NodeId frameId = frame->frameId ? frame->frameId
                                                       : frame->gui->getId();
            if (frameId == id) return frame.get();
        }
        return nullptr;
    }

    NodeActionGui* resolveFrameActionGui(ed::NodeId id, BaseNodeGui** visualGui = nullptr) const {
        if (visualGui) *visualGui = nullptr;

        if (const FrameNode* frame = findFrameNodeById(id)) {
            if (visualGui) *visualGui = frame->gui;
            if (frame->actionGui) return frame->actionGui;
            if (frame->gui) return frame->gui;
        }

        NodeActionGui* action = findNodeActionGui(id);
        if (visualGui && action)
            *visualGui = dynamic_cast<BaseNodeGui*>(action);
        return action;
    }

    BaseNodeGui* treeBottomResizeCandidate(const ImVec2& mouseCanvas) const {
        // This is intentionally a bottom-edge-only handle. At the junction of
        // two compact rows it therefore selects the upper node deterministically,
        // avoiding the ambiguous native Bottom/Top overlap altogether.
        const float zoom = std::max(0.001f, ed::GetCurrentZoom());
        const float tolerance = std::max(8.0f, m_resizePadding + 4.0f) / zoom;

        BaseNodeGui* best = nullptr;
        float bestDistance = std::numeric_limits<float>::infinity();
        float bestBottom = -std::numeric_limits<float>::infinity();

        for (FrameNode* frame : m_frameGraph.nodes(m_projection)) {
            if (!frame || !frame->gui || !frame->children.empty() || !frame->drawResize)
                continue;
            if (!isTreeFrame(frame))
                continue;

            const ed::NodeId id = frame->gui->getId();
            const ImVec2 pos = ed::GetNodePosition(id);
            const ImVec2 size = ed::GetNodeSize(id);
            if (size.x <= 0.0f || size.y <= 0.0f)
                continue;

            if (mouseCanvas.x < pos.x - tolerance ||
                mouseCanvas.x > pos.x + size.x + tolerance)
                continue;

            const float bottom = pos.y + size.y;
            const float distance = std::abs(mouseCanvas.y - bottom);
            if (distance > tolerance)
                continue;

            // Nearest bottom edge wins. If two are effectively tied, prefer the
            // lower bottom coordinate, which remains deterministic for nested rows.
            if (!best || distance < bestDistance - 0.001f ||
                (std::abs(distance - bestDistance) <= 0.001f && bottom > bestBottom)) {
                best = frame->gui;
                bestDistance = distance;
                bestBottom = bottom;
            }
        }
        return best;
    }

    void cancelNativeDragDuringTreeResize() {
        // processTreeResize() runs after ed::End(), so the renderer may
        // already have accepted and processed a native DragAction for the same
        // mouse gesture. Cancel it only if that drag actually contains the exact
        // tree node currently owned by the custom resize. This prevents a stale
        // tree-resize state from ever cancelling an unrelated SOFA child drag.
        if (!m_tree_resize_gui)
            return;

        auto* editor = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(m_Editor);
        auto* action = editor ? editor->GetCurrentAction() : nullptr;
        auto* drag = action ? action->AsDrag() : nullptr;
        if (!drag)
            return;

        bool containsResizedTreeNode = false;
        for (auto* object : drag->m_Objects) {
            auto* node = object ? object->AsNode() : nullptr;
            if (node && node->m_ID == m_tree_resize_gui->getId()) {
                containsResizedTreeNode = true;
                break;
            }
        }
        if (!containsResizedTreeNode)
            return;

        for (auto* object : drag->m_Objects) {
            if (object)
                object->UpdateDrag(ImVec2(0.0f, 0.0f));
        }

        drag->m_IsActive = false;
        drag->m_Clear = true;
    }

    bool processTreeResize() {
        const ImVec2 mouseCanvas = ed::ScreenToCanvas(ImGui::GetMousePos());

        if (m_tree_resize_gui) {
            // Suppress the native node drag generated by the same mouse gesture.
            // This must happen every frame because node-editor can try to accept a
            // new DragAction again while the button is still held.
            cancelNativeDragDuringTreeResize();

            // Persistent GUI objects normally survive frame-graph rebuilds, but do
            // not keep an interaction alive if its model disappeared meanwhile.
            if (!isKnownNodeActionGui(m_tree_resize_gui)) {
                if (m_resize_gui == m_tree_resize_gui)
                    m_resize_gui = nullptr;
                m_tree_resize_gui = nullptr;
                m_tree_resize_active = false;
                return true;
            }

            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                const double deltaY = static_cast<double>(mouseCanvas.y - m_tree_resize_mouse_down.y);
                const double minimumHeight = std::max(1.0, m_tree_resize_gui->getHeaderSize()[1]);
                const double newHeight = std::max(minimumHeight, m_tree_resize_before[1] + deltaY);
                m_tree_resize_gui->resize(m_tree_resize_before[0], newHeight);
                return true;
            }

            finishResizeHistory();
            m_tree_resize_gui = nullptr;
            m_tree_resize_active = false;
            return true;
        }

        // If the editor says a free-positioned node is currently hovered,
        // never let an overlapping tree resize band steal that gesture. Resolve
        // through FrameNode first so presentation-only SOFA child-layout nodes
        // are recognized even when their ID is absent from the model traversal.
        const ed::NodeId hoveredNodeId = ed::GetHoveredNode();
        if (hoveredNodeId) {
            if (const FrameNode* hoveredFrame = findFrameNodeById(hoveredNodeId)) {
                if (!isTreeFrame(hoveredFrame))
                    return false;
            } else if (auto* hoveredAction = findNodeActionGui(hoveredNodeId)) {
                if (auto* hoveredGui = dynamic_cast<BaseNodeGui*>(hoveredAction)) {
                    if (!isTreeGui(hoveredGui))
                        return false;
                }
            }
        }

        BaseNodeGui* hovered = treeBottomResizeCandidate(mouseCanvas);
        if (!hovered)
            return false;

        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
        if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            return false;

        // Finish any stale native resize transaction before starting the ASSIST
        // tree-specific one, then keep one immutable reference size/mouse point.
        finishResizeHistory();
        m_tree_resize_gui = hovered;
        m_tree_resize_active = true;
        m_tree_resize_mouse_down = mouseCanvas;
        m_tree_resize_before = hovered->getSize();
        m_resize_gui = hovered;
        m_resize_before = m_tree_resize_before;

        // In case node-editor already accepted a drag during this very frame,
        // cancel it immediately as well.
        cancelNativeDragDuringTreeResize();
        return true;
    }

    // Grouping preview affects only native Node Editor Z, not the persistent
    // node layout. Bring the complete target group (and its nested children)
    // in front of the dragged component, then restore the original ordering
    // as soon as the pointer leaves, Ctrl is released or the drag ends.
    void restoreGroupingZ() {
        ed::SetCurrentEditor(m_Editor);
        for (const auto& [id, z] : m_foregroundGroupZ)
            if (id && m_drawnNodeIds.count(id.Get()))
                ed::SetNodeZPosition(id, z);
        m_foregroundGroupZ.clear();
        m_foregroundGroup = nullptr;
    }

    void setGroupingTarget(ContextNodeGui* target) {
        m_grouping_group = target;
        if (m_foregroundGroup == target) return;
        restoreGroupingZ();
        if (!target) return;
        FrameNode* targetFrame = m_frameGraph.findNode(static_cast<BaseNodeGui*>(target));
        if (!targetFrame) return;

        float highestZ = 0.0f;
        std::function<void(const FrameNode*)> findTop =
            [&](const FrameNode* frame) {
                if (!frame) return;
                if (frame->gui) {
                    const ed::NodeId id = frame->frameId ? frame->frameId : frame->gui->getId();
                    if (id && m_drawnNodeIds.count(id.Get()))
                        highestZ = std::max(highestZ, ed::GetNodeZPosition(id));
                }
                for (const FrameNode* child : frame->children) findTop(child);
            };
        for (const FrameNode* frame : m_frameGraph.roots()) findTop(frame);

        std::function<void(const FrameNode*, float)> raise =
            [&](const FrameNode* frame, float depth) {
                if (!frame) return;
                if (frame->gui) {
                    const ed::NodeId id = frame->frameId ? frame->frameId : frame->gui->getId();
                    if (id && m_drawnNodeIds.count(id.Get())) {
                        m_foregroundGroupZ.emplace_back(id, ed::GetNodeZPosition(id));
                        ed::SetNodeZPosition(id, highestZ + depth + 1.0f);
                    }
                }
                for (const FrameNode* child : frame->children)
                    raise(child, depth + 1.0f);
            };
        raise(targetFrame, 0.0f);
        m_foregroundGroup = target;
    }

    void processActions() {
        // Commit the model reparenting only after ed::End, never while
        // FrameNode traversal or native drag interactions are in progress.
        if (m_ctrl_group_lift.gui) {
            if (m_ctrl_group_lift.finished) {
                if (m_ctrl_group_lift.commit && m_ctrl_group_lift.moved) {
                    do_group_or_ungroup(m_ctrl_group_lift.id);
                } else if (m_ctrl_group_lift.commit && !m_ctrl_group_lift.moved) {
                    // Ctrl-click on a nested component remains a selection
                    // toggle even when ASSIST intercepts the gesture.
                    if (m_ctrl_group_lift.wasSelected)
                        ed::DeselectNode(m_ctrl_group_lift.id);
                    else
                        ed::SelectNode(m_ctrl_group_lift.id, true);
                }
                m_ctrl_group_lift = {};
                m_ctrl_drag_moved = false;
                setGroupingTarget(nullptr);
            }
            return;
        }
        auto action = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(m_Editor)->GetCurrentAction();
        if (action == NULL) {
            finishDragHistory();
            finishResizeHistory();
            m_last_drag_pos = {0, 0};
            setGroupingTarget(nullptr);
            return;
        }

        if (ax::NodeEditor::Detail::DragAction * a = action->AsDrag()) {
            finishResizeHistory();
            for (unsigned i=0;i<a->m_Objects.size();i++) {
                auto node = a->m_Objects[i]->AsNode();
                if (node==NULL) continue;

                // Resolve the rendered frame first. SOFA child-layout nodes can
                // be presentation-only records whose editor ID/actionGui is not
                // discoverable by walking the core model hierarchy.
                BaseNodeGui* visualGui = nullptr;
                NodeActionGui* actionGui = resolveFrameActionGui(node->m_ID, &visualGui);
                if (!actionGui || !visualGui) continue;

                const FrameNode* dragFrame = findFrameNodeById(node->m_ID);

                // A detached component has two distinct editor identities:
                // the stationary placeholder in its parent, and the actual
                // movable node. Dragging or selecting the placeholder must
                // never change the real component's persistent position.
                if (dragFrame && dragFrame->placeholderId &&
                    dragFrame->placeholderId == node->m_ID)
                    continue;

                // SOFA nodes that own a tree can be represented by a presentation
                // placeholder while attached. That placeholder intentionally has a
                // no-op dragAction(), because structural rows inside the tree must not
                // move independently. The TreeRoot itself, however, is the movable
                // container: dispatch its drag to the real visual GUI so its persistent
                // position follows the canvas backend. Detached branches are standalone
                // for the same reason and must also use their real visual GUI.
                const bool moveVisualGui = dragFrame &&
                                           (dragFrame->layout == FrameNodeLayout::TreeRoot || dragFrame->detached);

                BaseNodeGui* stateGui = moveVisualGui
                                            ? visualGui
                                            : dynamic_cast<BaseNodeGui*>(actionGui);
                if (!stateGui) stateGui = visualGui;

                if (!m_drag_before.count(stateGui))
                    m_drag_before[stateGui] = stateGui->getPosition();
                m_drag_active = true;

                const auto prev_pos = visualGui->get_absolute_position();
                const auto cur_pos = ed::GetNodePosition(node->m_ID);

                const Vec2d displacement = Vec2d{
                    cur_pos.x - prev_pos[0],
                    cur_pos.y - prev_pos[1]
                };

                if (findDataViewNode(node->m_ID)) {
                    // A Data View has no model-parent transform. Store the
                    // editor's absolute canvas position, not a delta derived
                    // from the source node or the previous mouse frame.
                    visualGui->setPosition(Vec2d(cur_pos.x, cur_pos.y));
                } else if (moveVisualGui)
                    visualGui->dragAction(this, displacement);
                else
                    actionGui->dragAction(this, displacement);

                if (ImGui::GetIO().KeyCtrl) {
                    // Arm only on a real Ctrl-drag, never on Ctrl-click.
                    // Once armed, resolve the target even on stationary frames,
                    // so the pending-drop highlight cannot become stale.
                    if (std::abs(displacement[0]) > 1e-6 ||
                        std::abs(displacement[1]) > 1e-6)
                        m_ctrl_drag_moved = true;
                    if (m_ctrl_drag_moved)
                        try_group_or_ungroup(node->m_ID);
                }
            }
        } else if (ax::NodeEditor::Detail::SizeAction * a = action->AsSize()) {
            // SizeAction is special: the canvas backend resizes the helper/proxy
            // node created by the GUI resize object, not necessarily the visual
            // FrameNode itself.  Keep the historical pointer-backed lookup here;
            // resolving this ID through EditorFrameGraph makes ordinary canvas
            // nodes and contexts silently stop resizing.
            NodeActionGui* obj = a->m_SizedNode
                                     ? a->m_SizedNode->ID().AsPointer<NodeActionGui>()
                                     : nullptr;
            if (obj) {
                BaseNodeGui* gui = dynamic_cast<BaseNodeGui*>(obj);
                if (gui && isTreeGui(gui)) {
                    // Tree rows are positioned by the renderer every frame, so
                    // native top/bottom resizing fights SetNodePosition().  The
                    // ASSIST-owned bottom-edge handler processTreeResize() owns
                    // those rows instead.
                } else {
                    if (gui && m_resize_gui != gui) {
                        finishResizeHistory();
                        m_resize_gui = gui;
                        m_resize_before = gui->getSize();
                    }
                    obj->resizeAction(this);
                }
            }
        }

        const ImGuiIO& io = ImGui::GetIO();
        if (io.KeyCtrl) {
            if (io.MouseReleased[ImGuiMouseButton_Left]) {
                if (m_ctrl_drag_moved) do_group_or_ungroup();
                m_ctrl_drag_moved = false;
                setGroupingTarget(nullptr);
            }
        } else {
            if (io.MouseReleased[ImGuiMouseButton_Left]) m_ctrl_drag_moved = false;
            setGroupingTarget(nullptr);
        }
    }

    // ASSIST owns ambiguous node-vs-link interaction policy.  Keep this next
    // to the frame graph that supplies the rendered node geometry instead of
    // hiding it behind an ax::NodeEditor compatibility macro.
    FrameNode* localNodeUnderMouse() {
        const ImVec2 mouse = ed::ScreenToCanvas(ImGui::GetMousePos());
        FrameNode* best = nullptr;
        float bestZ = 0.0f;

        std::vector<FrameNode*> pending;
        pending.reserve(m_frameGraph.roots().size());
        for (FrameNode* root : m_frameGraph.roots())
            if (root) pending.push_back(root);

        while (!pending.empty()) {
            FrameNode* frame = pending.back();
            pending.pop_back();
            if (!frame) continue;

            const bool accepted = EditorFrameGraph::accepts(m_projection, frame->domain);
            if (accepted && frame->gui && frame->gui->p_visible.getValue()) {
                const ed::NodeId id = frame->frameId ? frame->frameId : frame->gui->getId();
                if (id) {
                    const ImVec2 pos = ed::GetNodePosition(id);
                    const ImVec2 size = ed::GetNodeSize(id);
                    if (size.x > 0.0f && size.y > 0.0f
                        && mouse.x >= pos.x && mouse.x <= pos.x + size.x
                        && mouse.y >= pos.y && mouse.y <= pos.y + size.y) {
                        const float z = ed::GetNodeZPosition(id);
                        if (!best || z >= bestZ) {
                            best = frame;
                            bestZ = z;
                        }
                    }
                }
            }

            const bool showChildren = frame->childrenVisible(m_projection);
            for (FrameNode* child : frame->children)
                if (child && (child->detached || showChildren))
                    pending.push_back(child);
        }
        return best;
    }

    // Build a floating visual from mouse-to-node canvas delta, including
    // Ctrl + mouse release, without modifying a relative p_position.
    void prepareFloatingGroupPreview() {
        if (!m_ctrl_group_lift.gui) return;
        const ImGuiIO& io = ImGui::GetIO();
        if (!io.KeyCtrl ||
            (!io.MouseDown[ImGuiMouseButton_Left] &&
             !io.MouseReleased[ImGuiMouseButton_Left])) {
            m_ctrl_group_lift = {};
            m_ctrl_drag_moved = false;
            setGroupingTarget(nullptr);
            return;
        }
        FrameNode* frame = m_frameGraph.findNode(m_ctrl_group_lift.gui);
        if (!frame || !frame->model) {
            m_ctrl_group_lift = {};
            m_ctrl_drag_moved = false;
            setGroupingTarget(nullptr);
            return;
        }
        const ImVec2 mouse = ed::ScreenToCanvas(ImGui::GetMousePos());
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Left, 3.0f))
            m_ctrl_group_lift.moved = true;
        if (m_ctrl_group_lift.moved) {
            frame->floatingGroupDrag = true;
            frame->floatingGroupPosition = Vec2d{
                m_ctrl_group_lift.nodeStart.x + mouse.x - m_ctrl_group_lift.mouseStart.x,
                m_ctrl_group_lift.nodeStart.y + mouse.y - m_ctrl_group_lift.mouseStart.y
            };
            m_ctrl_group_lift.dropPosition = ImVec2(
                static_cast<float>(frame->floatingGroupPosition[0]),
                static_cast<float>(frame->floatingGroupPosition[1]));
        }
    }

    void prepareLocalNodeDragBeforeInteractions() {
        const ImGuiIO& io = ImGui::GetIO();

        if (m_ctrl_group_lift.gui) {
            // Suppress the native action throughout this gesture, including
            // release, so a link underneath cannot capture the same click.
            ed::BlockInteractionsForCurrentFrame();
            if (!io.MouseDown[ImGuiMouseButton_Left]) {
                if (m_ctrl_group_lift.moved)
                    try_group_or_ungroup(m_ctrl_group_lift.id);
                m_ctrl_group_lift.finished = true;
                m_ctrl_group_lift.commit = io.KeyCtrl && io.MouseReleased[ImGuiMouseButton_Left];
                return;
            }
            if (m_ctrl_group_lift.moved) {
                m_ctrl_drag_moved = true;
                ed::SelectNode(m_ctrl_group_lift.id, false);
                try_group_or_ungroup(m_ctrl_group_lift.id);
            }
            return;
        }

        if (m_local_node_drag.active) {
            if (!m_local_node_drag.gui || !m_frameGraph.findNode(m_local_node_drag.gui)) {
                m_local_node_drag = {};
                return;
            }

            // Own the release frame as well so an underlying link cannot turn
            // the end of the node drag into a link click/selection.
            ed::BlockInteractionsForCurrentFrame();
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                m_local_node_drag = {};
                return;
            }

            const ImVec2 mouse = ed::ScreenToCanvas(ImGui::GetMousePos());
            const Vec2d displacement{
                static_cast<double>(mouse.x - m_local_node_drag.lastMouse.x),
                static_cast<double>(mouse.y - m_local_node_drag.lastMouse.y)
            };
            if (std::abs(displacement[0]) > 1e-6 || std::abs(displacement[1]) > 1e-6) {
                const ImVec2 before = ed::GetNodePosition(m_local_node_drag.id);
                m_local_node_drag.gui->dragAction(this, displacement);
                ed::SetNodePosition(
                    m_local_node_drag.id,
                    ImVec2(before.x + static_cast<float>(displacement[0]),
                           before.y + static_cast<float>(displacement[1])));
            }
            m_local_node_drag.lastMouse = mouse;
            ed::SelectNode(m_local_node_drag.id, false);
            return;
        }

        // In a tree preview the parent recomputes the child's position every
        // frame. Take ownership of Ctrl-drag before native node picking does,
        // and later draw that one leaf at a cursor-relative free position.
        if (io.KeyCtrl && ImGui::IsMouseClicked(ImGuiMouseButton_Left)
            && !ed::GetHoveredPin() && !m_opened_frame) {
            FrameNode* frame = localNodeUnderMouse();
            if (frame && frame->gui && frame->model && frame->parent &&
                !dynamic_cast<core::BaseNodeContext*>(frame->model) &&
                dynamic_cast<core::GroupNode*>(frame->parent->model)) {
                const ed::NodeId id = frame->frameId ? frame->frameId : frame->gui->getId();
                if (id) {
                    const int capacity = ed::GetSelectedObjectCount();
                    std::vector<ed::NodeId> selected(capacity);
                    const int count = ed::GetSelectedNodes(selected.data(), capacity);
                    const auto end = selected.begin() + std::max(0, count);
                    const bool wasSelected = std::find(selected.begin(), end, id) != end;
                    m_ctrl_group_lift.gui = frame->gui;
                    m_ctrl_group_lift.id = id;
                    m_ctrl_group_lift.mouseStart = ed::ScreenToCanvas(ImGui::GetMousePos());
                    m_ctrl_group_lift.nodeStart = ed::GetNodePosition(id);
                    m_ctrl_group_lift.wasSelected = wasSelected;
                    ed::BlockInteractionsForCurrentFrame();
                    return;
                }
            }
        }

        if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left) || io.KeyCtrl)
            return;
        if (ed::GetHoveredPin() || ed::GetHoveredNode())
            return;

        FrameNode* frame = localNodeUnderMouse();
        if (!frame || !frame->gui)
            return;

        const ed::NodeId id = frame->frameId ? frame->frameId : frame->gui->getId();
        if (!id)
            return;

        m_local_node_drag.gui = frame->gui;
        m_local_node_drag.id = id;
        m_local_node_drag.lastMouse = ed::ScreenToCanvas(ImGui::GetMousePos());
        m_local_node_drag.active = true;
        ed::SelectNode(id, false);
        ed::BlockInteractionsForCurrentFrame();
    }

    void preferLocalNodeSelectionAfterInteractions() {
        const ImGuiIO& io = ImGui::GetIO();
        if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left) || io.KeyCtrl)
            return;
        if (ed::GetHoveredPin() || ed::GetHoveredNode())
            return;

        FrameNode* best = localNodeUnderMouse();
        if (!best || !best->gui)
            return;

        const ed::NodeId id = best->frameId ? best->frameId : best->gui->getId();
        if (id)
            ed::SelectNode(id, false);
    }

    ax::NodeEditor::EditorContext * getEditor() { return m_Editor; }

    inline ax::NodeEditor::Detail::EditorContext* getNodeEditor() {
        return (ax::NodeEditor::Detail::EditorContext*) m_Editor;
    }

    bool show_data_links() { return m_show_data_links; }
    bool show_signals() { return m_show_signals; }
    bool show_tasks() { return m_show_tasks; }

    void try_group_or_ungroup(ed::NodeId id) {
        if (!m_context_view || m_opened_frame) {
            setGroupingTarget(nullptr);
            return;
        }

        const ImVec2 pos = ed::ScreenToCanvas(ImGui::GetMousePos());
        // A nested group's rectangle may not be a top-level entry in the
        // current view. Test the lifted component's own parent first so a
        // drop back inside that rectangle cannot silently target the root.
        if (m_ctrl_group_lift.gui) {
            if (const FrameNode* lifted = m_frameGraph.findNode(m_ctrl_group_lift.gui)) {
                if (lifted->parent) {
                    if (auto* parent = dynamic_cast<ContextNodeGui*>(lifted->parent->gui)) {
                        if (auto* target = parent->can_group(id, pos, this)) {
                            setGroupingTarget(target);
                            return;
                        }
                    }
                }
            }
        }
        for (auto n : m_context_view->getNodes()) {
            if (auto* g = dynamic_cast<core::GroupNode*>(n)) {
                auto* groupGui = NodeEditor::toGui<ContextNodeGui>(g);
                if (!groupGui) continue;
                if (auto* target = groupGui->can_group(id, pos, this)) {
                    setGroupingTarget(target);
                    return;
                }
            }
        }
        setGroupingTarget(nullptr);
    }

    void do_group_or_ungroup(ed::NodeId explicitNode = ed::NodeId::Invalid) {
        std::vector<ed::NodeId> selectedNodesId;
        if (explicitNode) {
            // Move only the grabbed leaf, not other Ctrl-selected nodes.
            selectedNodesId.push_back(explicitNode);
        } else {
            selectedNodesId.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodesId.data(), static_cast<int>(selectedNodesId.size()));
            selectedNodesId.resize(nodeCount);

            auto action = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(m_Editor)->GetCurrentAction();
            if (action != NULL) {
                if (ax::NodeEditor::Detail::DragAction * a = action->AsDrag()) {
                    for (unsigned i=0;i<a->m_Objects.size();i++) {
                        auto node = a->m_Objects[i]->AsNode();
                        if (node) selectedNodesId.push_back(node->m_ID);
                    }
                }
            }
        }

        core::ContainerContext* new_context;
        ImVec2 new_context_pos = {0, 0};

        // move_back related stuff is meant to move nodes inside empty group, instead of moving the empty group around the nodes
        bool move_back_nodes = false;
        Vec2d move_back_displacement(std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity());

        // m_grouping_group is transient interaction state. Never dereference it
        // unless it still belongs to the current model hierarchy.
        if (m_grouping_group && !isKnownNodeActionGui(m_grouping_group))
            m_grouping_group = nullptr;

        if(m_grouping_group) {
            new_context = m_grouping_group->getNodeContext();
            move_back_nodes = new_context && new_context->getNodes().empty();
            new_context_pos = ed::GetNodePosition(m_grouping_group->getId());
            new_context_pos.y += m_grouping_group->getHeaderSize()[1];
        } else {
            new_context = m_context_view;
        }

        if (!new_context) {
            m_grouping_group = nullptr;
            m_drag_before.clear();
            m_drag_active = false;
            return;
        }

        if (explicitNode && m_ctrl_group_lift.gui) {
            auto* lifted = dynamic_cast<GeneralNodeGui*>(m_ctrl_group_lift.gui);
            if (lifted && lifted->getNode()->getContainerContext() == new_context) {
                // Releasing inside the original group is a move within that
                // group, not a reparenting operation. A tree preview owns its
                // row positions, so keep that row instead of storing a free
                // coordinate that the next layout pass would ignore.
                if (!isTreeFrame(m_frameGraph.findNode(lifted))) {
                    const Vec2d before = lifted->getPosition();
                    const Vec2d after{
                        m_ctrl_group_lift.dropPosition.x - new_context_pos.x,
                        m_ctrl_group_lift.dropPosition.y - new_context_pos.y};
                    lifted->setPosition(after);
                    if (before != after) {
                        const GraphProjection projection = m_projection;
                        record({
                            [lifted, before, projection]() { setStoredPosition(lifted, projection, before); },
                            [lifted, after, projection]() { setStoredPosition(lifted, projection, after); }
                        });
                    }
                }
                m_drag_before.clear();
                m_drag_active = false;
                m_grouping_group = nullptr;
                return;
            }
        }

        // DataViews are not BaseNodes: use the same Ctrl-drop target but
        // never pass their source to ContainerContext::moveNodes().
        std::unordered_set<DataViewPresentation*> movedViews;
        for (const auto id : selectedNodesId) {
            auto entry = findDataViewNode(id);
            if (!entry || entry->context == new_context ||
                !movedViews.insert(entry.get()).second) continue;
            auto* beforeContext = entry->context;
            const Vec2d beforePosition = m_drag_before.count(entry->gui.get())
                ? m_drag_before[entry->gui.get()] : entry->position;
            const ImVec2 offset = ed::GetNodePosition(id) - new_context_pos;
            const Vec2d afterPosition(offset.x, offset.y);
            if (!moveDataView(entry, new_context, afterPosition)) {
                entry->position = beforePosition;
                entry->gui->setPosition(beforePosition);
                continue;
            }
            record({[this, entry, beforeContext, beforePosition]() {
                        moveDataView(entry, beforeContext, beforePosition);
                    },
                    [this, entry, new_context, afterPosition]() {
                        moveDataView(entry, new_context, afterPosition);
                    }});
        }

        std::unordered_set<core::BaseNode*> selectedNodes;
        for (unsigned i=0;i<selectedNodesId.size();i++) {
            NodeActionGui * act = findNodeActionGui(selectedNodesId[i]);
            if (!act || act == m_grouping_group) continue;
            if (GeneralNodeGui* nodegui = dynamic_cast<GeneralNodeGui*>(act)) {
                if(nodegui->getNode()->getContainerContext() == new_context) continue; // prevent inserting a node in its current group
                selectedNodes.insert(nodegui->getNode());
            } if(ContextNodeGui* contextgui = dynamic_cast<ContextNodeGui*>(act)) {
                if(contextgui->getNodeContext()->getContainerContext() == new_context) continue; // prevent inserting a node in its current group
                selectedNodes.insert(contextgui->getNodeContext());
            }
        }

        std::vector<core::BaseNode*> move_nodes;
        for (auto n : selectedNodes) move_nodes.push_back(n);
        struct MoveState { core::BaseNode* node; core::ContainerContext* beforeContext; Vec2d beforePosition; };
        std::vector<MoveState> before_states;
        for (auto* n : move_nodes)
            if (auto* gui = NodeEditor::toGui(n))
                before_states.push_back({n, n->getContainerContext(),
                                         m_drag_before.count(gui) ? m_drag_before[gui] : gui->getPosition()});
        new_context->moveNodes(move_nodes);

        //     if (n->getContainerContext()->)
        //     // n->setContainerContext(new_context);
        //     // if(n->getContainerContext() != new_context) continue; // failed to group
        // }

        for (auto n : selectedNodes) {
            if(auto gui = NodeEditor::toGui(n)) {
                // A lifted tree child is painted at a temporary free canvas
                // position. The backend ID can still report its old tree slot
                // when reparenting runs after ed::End().
                const auto abs_pos = explicitNode && gui == m_ctrl_group_lift.gui
                    ? m_ctrl_group_lift.dropPosition
                    : ed::GetNodePosition(gui->getId());

                auto offset = abs_pos - new_context_pos;

                gui->setPosition(offset.x, offset.y);

                if(move_back_nodes) {
                    move_back_displacement[0] = std::min(move_back_displacement[0], gui->getPosition()[0]);
                    move_back_displacement[1] = std::min(move_back_displacement[1], gui->getPosition()[1]);
                }
            }
        }

        if(move_back_nodes) {
            move_back_displacement -= Vec2d(size_padding_x() + 40, 15);
            for(auto n : selectedNodes) {
                if(n->getContainerContext() != new_context) continue; // failed to group, do not move
                if(auto gui = NodeEditor::toGui(n)) {
                    gui->translate(-move_back_displacement);
                }
            }
        }

        struct FullMoveState { core::BaseNode* node; core::ContainerContext* beforeContext;
            Vec2d beforePosition; core::ContainerContext* afterContext; Vec2d afterPosition; };
        std::vector<FullMoveState> moves;
        for (auto& state : before_states)
            if (auto* gui = NodeEditor::toGui(state.node))
                moves.push_back({state.node, state.beforeContext, state.beforePosition,
                                 state.node->getContainerContext(), gui->getPosition()});
        const GraphProjection historyProjection = m_projection;
        if (!moves.empty()) record({
                [moves, historyProjection]() { for (auto& s : moves) { s.beforeContext->moveNode(s.node); setStoredPosition(NodeEditor::toGui(s.node), historyProjection, s.beforePosition); } },
                [moves, historyProjection]() { for (auto& s : moves) { s.afterContext->moveNode(s.node); setStoredPosition(NodeEditor::toGui(s.node), historyProjection, s.afterPosition); } }
            });
        m_drag_before.clear();
        m_drag_active = false;

        m_grouping_group=NULL;
    }

    bool & get_show_flow() { return m_show_flow; }
    bool & get_save_view() { return m_save_view; }
    bool & get_show_data_links() { return m_show_data_links; }
    bool & get_show_signals() { return m_show_signals; }
    bool & get_show_tasks() { return m_show_tasks; }
    bool & get_show_widget() { return m_show_widget; }
    Vec4f & get_task_color() override { return m_task_color; }
    Vec4f & get_data_color() override { return m_data_color; }
    Vec4f & get_group_color() override { return m_group_color; }
    Vec4f & get_block_color() override { return m_block_color; }

    float & get_resizePadding() override { return m_resizePadding; }

    bool get_show_external() override { return d_show_external.getValue(); }
    void set_show_external(bool b) override { d_show_external.setValue(b); }
    bool get_show_internal_signals() const override { return d_show_internal_signals.getValue(); }


    ContextNodeGui * getGroupingGroup() override { return m_grouping_group;}

    MenuNodeView * getMenu() { return &m_menu; }
    void setContextMenuFactory(std::shared_ptr<NodeContextMenuFactory> factory) {
        m_contextMenuFactory = std::move(factory);
    }

    const std::unordered_set<LinkGui * > & getLinks() { return NodeEditor::getContext()->m_links; }

    void draw_tool_tip(core::Allocator * t, std::function<void()> d, int priority = 0) override {
        if (!t || !d) return;
        // Several visual layers can overlap the same mouse position (task row,
        // pin, node body).  Keep the most specific tooltip requested this frame
        // instead of letting a later generic node hover overwrite it.
        if (m_tooltip && priority < m_tooltip_priority) return;
        if (m_tooltip) m_tooltip->del_delete_callback(this);

        m_tooltip = t;
        m_tooltip_priority = priority;
        m_draw_tool_tip = std::move(d);

        m_tooltip->add_delete_callback(this,[this]() {
            if (m_tooltip) m_tooltip->del_delete_callback(this);
            m_tooltip = NULL;
            m_tooltip_priority = -1;
            m_draw_tool_tip = {};
        });
    }

    BaseNodeGui* getOpenedFrame() const override {
        return (m_splitPane && m_parentView) ? m_parentView->getOpenedFrame() : m_opened_frame;
    }

    void setContext(core::ContainerContext* context) override {
        if (m_splitPane && m_parentView) {
            m_parentView->setContext(context);
            return;
        }
        // Selecting an existing navigation tab is still a context navigation:
        // a focused SOFA subframe may be open inside that very same context.
        if (!context || (context == m_context_view && !m_opened_frame)) return;
        m_navigationChangedThisFrame = true;
        rememberContextView(m_context_view);
        rememberContextSelection();
        ed::SetCurrentEditor(m_Editor);
        ed::ClearSelection(); // Restore the destination tab's selection after rendering.
        m_selectionRestorePending = true;
        m_pending_reveal_node = nullptr;
        m_opened_frame = nullptr;
        m_frameNavigation.clear();
        m_ctrl_group_lift = {};
        m_ctrl_drag_moved = false;
        setGroupingTarget(nullptr);
        m_context_view = context;
        m_change_context = true;
        m_visibleLinkBounds.clear();
    }

    void enterFrame(BaseNodeGui* frame) override {
        if (!frame) return;
        if (m_splitPane && m_parentView) {
            m_parentView->enterFrame(frame);
            return;
        }
        core::ContainerContext* parent = frame->getContext();
        if (!parent) return;
        if (frame == m_opened_frame && parent == m_context_view) return;
        if (parent != m_context_view) {
            // setContext already saves and clears the previous selection.
            setContext(parent);
        } else {
            rememberContextView(m_context_view);
            rememberContextSelection();
            ed::SetCurrentEditor(m_Editor);
            ed::ClearSelection();
        }
        m_navigationChangedThisFrame = true;
        m_frameNavigation.push_back(m_opened_frame);
        m_opened_frame = frame;
        m_selectionRestorePending = true;
        m_change_context = true;
        m_visibleLinkBounds.clear();
    }

    void leaveFrame() {
        if (m_splitPane && m_parentView) { m_parentView->leaveFrame(); return; }
        if (!m_opened_frame) return;
        m_navigationChangedThisFrame = true;
        rememberContextView(m_context_view);
        rememberContextSelection();
        ed::SetCurrentEditor(m_Editor);
        ed::ClearSelection();
        m_selectionRestorePending = true;
        m_pending_reveal_node = nullptr;
        m_opened_frame = m_frameNavigation.empty() ? nullptr : m_frameNavigation.back();
        if (!m_frameNavigation.empty()) m_frameNavigation.pop_back();
        m_change_context = true;
        m_visibleLinkBounds.clear();
    }

    void revealNode(core::BaseNode* node) override {
        if (!node) return;
        if (auto* owner = node->getContainerContext())
            if (owner != m_context_view) setContext(owner);
        m_pending_reveal_node = node;
    }

    core::ContainerContext* getContext() override { return m_context_view; }
    void requestTaskContextMenu(core::BaseNode* node, const std::string& taskName) override {
        if (!m_contextMenuFactory || !node || taskName.empty()) return;
        m_contextTaskNode = node;
        m_contextTaskName = taskName;
        m_nodePopupRequested = true;
    }
    core::ContainerContext* getNavigationRoot() const override {
        return m_navigationRoot;
    }
    void setNavigationRoot(core::ContainerContext* context) {
        m_navigationRoot = context;
    }
    // Offline editors own their document without attaching it to the running
    // simulation. Retaining the root also makes context lifetime checks safe.
    void setOwnedNavigationRoot(std::shared_ptr<core::BaseNodeContext> root) {
        setNavigationRoot(root.get());
        setContext(root.get());
        m_ownedNavigationRoot = std::move(root);
    }

    void setExpanded(ContextNodeGui* context, bool expanded) override {
        if (!context || context->isExpanded() == expanded) return;
        const bool before = context->isExpanded();
        if (expanded) context->expand(); else context->shrink();
        record({[context, before]() { before ? context->expand() : context->shrink(); },
                [context, expanded]() { expanded ? context->expand() : context->shrink(); }});
    }

    inline Vec2d getOrigin() {
        if(auto context = dynamic_cast<core::BaseNodeContext*>(m_context_view)) {
            auto gui = NodeEditor::toGui(context);
            return gui->get_absolute_position() + Vec2d{0, gui->getHeaderSize()[1]};
        }
        return {0, 0};
    }

private:
    struct HistoryEntry { std::function<void()> undo, redo; };

    static void setStoredPosition(BaseNodeGui* gui, GraphProjection projection, const Vec2d& position) {
        if (!gui) return;
        // Data Views are presentation-only and have no projection-specific
        // model position. Undo/redo must update the position actually drawn.
        if (dynamic_cast<DataViewNodeGui*>(gui) || projection == GraphProjection::Mixed)
            gui->setPosition(position);
        else gui->setProjectedPosition(projection == GraphProjection::TaskFlow, position);
    }

    void record(HistoryEntry entry) {
        if (m_replaying || presentationAdapter) return;
        m_history.resize(m_history_cursor);
        m_history.push_back(std::move(entry));
        m_history_cursor = m_history.size();
    }

    void undo() {
        if (!m_history_cursor) return;
        m_replaying = true;
        m_history[--m_history_cursor].undo();
        m_replaying = false;
    }

    void redo() {
        if (m_history_cursor >= m_history.size()) return;
        m_replaying = true;
        m_history[m_history_cursor++].redo();
        m_replaying = false;
    }

    static BaseSocket* socketFor(core::BaseConnectable* connectable, SocketType type) {
        auto* pin = NodeEditor::toPinGui(connectable);
        if (!pin) return nullptr;
        if (type == INPUT)
            if (auto* input = dynamic_cast<InputPin*>(pin)) return input->getInSocket();
        if (type == OUTPUT)
            if (auto* output = dynamic_cast<OutputPin*>(pin)) return output->getOutSocket();
        return nullptr;
    }

    static void connectEndpoints(core::BaseConnectable* a, SocketType at,
                                 core::BaseConnectable* b, SocketType bt) {
        auto* sa = socketFor(a, at); auto* sb = socketFor(b, bt);
        if (!sa || !sb) return;
        sa->connect(sb); sb->connect(sa);
    }

    static void disconnectEndpoints(core::BaseConnectable* a, SocketType at,
                                    core::BaseConnectable* b, SocketType bt) {
        auto* sa = socketFor(a, at); auto* sb = socketFor(b, bt);
        if (!sa || !sb) return;
        auto links = sa->get_raw_links();
        for (auto& link : links) {
            if ((link->getInputSocket() == sa && link->getOutputSocket() == sb)
                || (link->getInputSocket() == sb && link->getOutputSocket() == sa)) {
                link->disconnect(); return;
            }
        }
    }

    void recordConnection(BaseSocket* a, BaseSocket* b, bool creation) {
        if (!a || !b) return;
        auto* ac = a->getConnectable(); auto* bc = b->getConnectable();
        auto at = a->type(); auto bt = b->type();
        HistoryEntry entry{
            [=]() { creation ? disconnectEndpoints(ac, at, bc, bt) : connectEndpoints(ac, at, bc, bt); },
            [=]() { creation ? connectEndpoints(ac, at, bc, bt) : disconnectEndpoints(ac, at, bc, bt); }
        };
        record(std::move(entry));
    }

    void finishDragHistory() {
        if (!m_drag_active) return;
        std::vector<std::pair<BaseNodeGui*, std::pair<Vec2d, Vec2d>>> moved;
        for (auto& [gui, before] : m_drag_before) {
            auto after = gui->getPosition();
            if (before != after) moved.push_back({gui, {before, after}});
        }
        const GraphProjection historyProjection = m_projection;
        if (!moved.empty()) record({
                [moved, historyProjection]() { for (auto& e : moved) setStoredPosition(e.first, historyProjection, e.second.first); },
                [moved, historyProjection]() { for (auto& e : moved) setStoredPosition(e.first, historyProjection, e.second.second); }
            });
        m_drag_before.clear(); m_drag_active = false;
    }

    void finishResizeHistory() {
        if (!m_resize_gui) return;
        auto* gui = m_resize_gui;
        auto before = m_resize_before;
        auto after = gui->getSize();
        if (before != after) record({
                [gui, before]() { gui->resize(before[0], before[1]); },
                [gui, after]() { gui->resize(after[0], after[1]); }
            });
        m_resize_gui = nullptr;
    }

    bool m_change_context;
    bool m_fit_all_requested = false;
    std::unordered_map<const void*, ContextCameraState> m_context_camera;
    std::unordered_map<const void*, ContextSelectionState> m_context_selections;
    bool m_selectionRestorePending = false;
    core::BaseNode* m_pending_reveal_node = nullptr;

    ax::NodeEditor::EditorContext* m_Editor;

    unsigned m_reset_view_later;
    bool m_save_view;
    bool m_show_data_links;
    bool m_show_signals;
    bool m_show_tasks;
    bool m_show_widget;
    bool m_show_flow;
    std::unordered_set<LinkGui*> m_user_delete_link;
    std::unordered_set<NodeActionGui*> m_user_delete_node;

    Vec4f m_task_color;
    Vec4f m_data_color;
    Vec4f m_group_color;
    Vec4f m_block_color;

    float m_resizePadding;

    MenuNodeView m_menu;
    std::shared_ptr<NodeContextMenuFactory> m_contextMenuFactory;

    std::string m_buffer;
    bool m_creationPopupRequested = false;
    bool m_creationPopupVisible = false;
    bool m_nodePopupRequested = false;
    bool m_nodePopupVisible = false;
    core::BaseNode* m_contextTaskNode = nullptr;
    std::string m_contextTaskName;
    bool m_nodeRenamePopupRequested = false;
    bool m_nodeRenamePopupVisible = false;
    std::weak_ptr<core::BaseNode> m_nodeRenameTarget;
    std::string m_nodeRenameName;
    bool m_nodeRenameInvalid = false;
    bool m_pinPopupRequested = false;
    bool m_pinPopupVisible = false;
    ed::NodeId m_nodePopupAttachmentId;
    ImVec2 m_nodePopupAttachmentMin{0.0f, 0.0f};
    ImVec2 m_nodePopupAttachmentMax{0.0f, 0.0f};
    bool m_nodePopupAttachmentRectValid = false;
    std::vector<MenuLeafHit<core::ClassEntry>> m_creationLastVisibleLeaves;
    core::ContainerContext* m_creationPopupContext = nullptr;
    core::ContainerContext* m_creationFactoryContext = nullptr;
    detail::PendingNodeCreation m_pendingCreation;
    detail::PendingGroupCreation m_pendingGroupCreation;
    std::vector<detail::PendingGroupCreation::NodePosition> m_groupPopupSelection;
    DataViewReference m_pendingViewSource;
    DataViewReference m_copiedDataViewSource;
    std::vector<DataViewPresentationPtr> m_dataViews;
    std::vector<std::unique_ptr<FrameNode>> m_dataViewFrames;
    core::ContainerContext* m_pendingViewContext = nullptr;
    ImVec2 m_pendingViewPosition{0.0f, 0.0f};
    ImVec2 m_dataViewPopupPosition{0.0f, 0.0f};

    // Per-view, per-projection canvas-space link bounds for conservative
    // culling. Their endpoint identity is checked every time before reuse.
    std::unordered_map<LinkGui*, CachedLinkBounds> m_visibleLinkBounds;
    core::ContainerContext* m_cullContext = nullptr;
    GraphProjection m_cullProjection = GraphProjection::Mixed;
    unsigned m_culledRootCount = 0;

    ImVec2 openPopupPosition;
    ed::NodeId m_contextNodeId;
    ed::PinId m_contextPinId;
    ed::PinId m_connectionDragSource = ed::PinId::Invalid;

    ContextNodeGui * m_grouping_group;
    // Non-owning, never dereferenced after a deletion; Z snapshots are only
    // restored for node IDs submitted in the current render frame.
    ContextNodeGui* m_foregroundGroup = nullptr;
    std::vector<std::pair<ed::NodeId, float>> m_foregroundGroupZ;
    core::ContainerContext * m_context_view;
    core::ContainerContext * m_navigationRoot = nullptr;
    std::shared_ptr<core::BaseNodeContext> m_ownedNavigationRoot;
    BaseNodeGui* m_opened_frame = nullptr; // Non-owning: validated by every FrameGraph build
    bool m_navigationChangedThisFrame = false; // Ignore stale backend double clicks
    std::vector<BaseNodeGui*> m_frameNavigation;
    NodeView* m_parentView = nullptr;
    GraphProjection m_projection;
    bool m_splitPane = false;
    bool m_windowDisplayed = false;
    bool m_taskTimelineActive = false;
    bool m_taskTimelineCaptureEnabled = true;
    bool m_taskTimelinePaused = false;
    core::helper::AdvancedTimer::WallClock::time_point m_taskTimelineOpenedAt{};
    std::vector<TaskTimelineEntry> m_taskTimelineFrozen;
    std::unique_ptr<NodeView> m_signalSplitView;
    ImVec2 m_last_drag_pos = {0, 0};
    struct LocalNodeDragState {
        BaseNodeGui* gui = nullptr;
        ed::NodeId id;
        ImVec2 lastMouse{0.0f, 0.0f};
        bool active = false;
    };
    LocalNodeDragState m_local_node_drag;
    struct CtrlGroupLiftState {
        BaseNodeGui* gui = nullptr;
        ed::NodeId id;
        ImVec2 mouseStart{0.0f, 0.0f};
        ImVec2 nodeStart{0.0f, 0.0f};
        ImVec2 dropPosition{0.0f, 0.0f};
        bool moved = false;
        bool wasSelected = false;
        bool finished = false;
        bool commit = false;
    };
    CtrlGroupLiftState m_ctrl_group_lift;

    std::vector<HistoryEntry> m_history;
    std::size_t m_history_cursor = 0;
    bool m_replaying = false;
    bool m_drag_active = false;
    bool m_ctrl_drag_moved = false;
    std::map<BaseNodeGui*, Vec2d> m_drag_before;
    BaseNodeGui* m_resize_gui = nullptr;
    Vec2d m_resize_before{0, 0};
    BaseNodeGui* m_tree_resize_gui = nullptr;
    bool m_tree_resize_active = false;
    ImVec2 m_tree_resize_mouse_down{0, 0};
    Vec2d m_tree_resize_before{0, 0};

    core::Allocator * m_tooltip;
    std::function<void()> m_draw_tool_tip;
    int m_tooltip_priority = -1;
    HoverDelay m_tooltipHover;
    EditorFrameGraph m_frameGraph;
    bool m_frameDiagnosticsEnabled = false;
    FrameRenderStats m_frameRenderStats;
    std::unordered_set<std::uintptr_t> m_drawnNodeIds, m_drawnPinIds, m_drawnLinkIds;
};



}
