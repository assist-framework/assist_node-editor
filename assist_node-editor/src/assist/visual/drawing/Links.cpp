#include <assist/visual/drawing/Links.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/ExportedPins.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/EditorFrameGraph.h>
#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/visual/ContainerDrawPolicy.h>

namespace assist::visual {

LinkGui::LinkGui(BaseSocket * in,BaseSocket * out)
    : m_linkID(this)
    , m_pinIn(in)
    , m_pinOut(out)
    , m_width(2.0)
    , m_color(1,1,1,1)
{}

// The resolved FrameNode is authoritative: a model whose saved GUI layout is
// ChildCanvas may be temporarily projected as TreeBranch inside a preview.
// No SOFA- or GroupNode-specific branch belongs in this policy.
struct ContextPresentation {
    FrameNodeLayout layout = FrameNodeLayout::ChildCanvas;
    bool expanded = true;
};

static ContextPresentation contextPresentation(core::BaseNodeContext* context) {
    auto* model = dynamic_cast<core::BaseNode*>(context);
    if (!model) return {};
    if (auto* frame = NodeEditor::findResolvedNode(model)) {
        // The currently opened context is presented by its children as an
        // editable graph, even if its persistent GUI uses TreeRoot elsewhere.
        if (frame->forceChildren) return {FrameNodeLayout::ChildCanvas, true};
        return {frame->layout,
                frame->expanded && frame->childrenVisible(NodeEditor::getActiveProjection())};
    }
    if (auto* gui = NodeEditor::toGui(model)) {
        auto* expandable = dynamic_cast<ExpandableNodeGui*>(gui);
        return {gui->getLayout(), !expandable || expandable->isExpanded()};
    }
    return {};
}

static BaseSocket * findSocketInContext(BaseSocket* socket, core::BaseNodeContext* n_ctx, SocketType type) {
    if (type == INPUT) {
        auto proxy = n_ctx->findExportedAsInput(socket->getConnectable());

        if (auto pin = NodeEditor::toPinGui<ProxyInputPin>(proxy)) {
            if (pin->get_proxy()->isMultiplex()) {
                auto m_plex = NodeEditor::toPinGui<BaseExternalNodePin>(pin->get_proxy()->getMultiplex());
                return m_plex->getExternalSocket();
            } else {
                return pin->getExternalSocket();
            }
        }
    } else {
        auto proxy = n_ctx->findExportedAsOutput(socket->getConnectable());

        if (auto pin = NodeEditor::toPinGui<ProxyOutputPin>(proxy)) {
            if (pin->get_proxy()->isMultiplex()) {
                auto m_plex = NodeEditor::toPinGui<BaseExternalNodePin>(pin->get_proxy()->getMultiplex());
                return m_plex->getExternalSocket();
            } else {
                return pin->getExternalSocket();
            }
        }
    }
    return NULL;
}

// Resolve a cross-context logical link one boundary at a time. A preview
// exposes its visible *real* child pin and does not paint the proxy. A graph
// (or any folded container) still resolves through the public proxy. This
// permits nested combinations of preview and graph without special-casing
// SOFA, GroupNode, or BlockNode.
static BaseSocket* findSocket(BaseSocket* socket, core::ContainerContext* lca, SocketType type) {
    if (!socket || !lca) return nullptr;
    auto* context = socket->getContainerContext();
    while (context && context != lca) {
        auto* group = dynamic_cast<core::BaseNodeContext*>(context);
        if (!group) return nullptr;
        const auto policy = contextPresentation(group);
        if (!directContainerPreviewLinks(policy.layout, policy.expanded)) {
            socket = findSocketInContext(socket, group, type);
            if (!socket) return nullptr;
        }
        context = context->getParent();
    }
    return context == lca ? socket : nullptr;
}

void LinkGui::disconnect() {
    if (m_pinIn == NULL || m_pinOut==NULL) return;

    // An internal proxy link owns the GUI object which owns this LinkGui.
    // Disconnect it once and return immediately: unexporting may destroy both
    // the proxy GUI and this link before the call returns.
    if (auto* external = dynamic_cast<BaseExternalNodePin*>(m_pinIn->get_pin())) {
        if (m_pinIn == external->getInternalSocket()) {
            m_pinIn->disconnect(m_pinOut);
            return;
        }
    }
    if (auto* external = dynamic_cast<BaseExternalNodePin*>(m_pinOut->get_pin())) {
        if (m_pinOut == external->getInternalSocket()) {
            m_pinOut->disconnect(m_pinIn);
            return;
        }
    }

    // if (m_pinIn->getContainerContext() != m_pinOut->getContainerContext()) {
    //     auto lca = core::RootContext::findLCA(m_pinIn->getContainerContext(),m_pinOut->getContainerContext());
    //     if (lca) {
    //         auto socket_input = findSocket(m_pinIn, lca, INPUT);
    //         auto socket_output = findSocket(m_pinOut,lca, OUTPUT);

    //         if (socket_input && socket_output) {
    //             // disconnection has to be done in the right order when dealing with external pins, so they can be properly be unexported
    //             if(dynamic_cast<BaseExternalNodePin*>(m_pinIn->get_pin())) {
    //                 socket_output->disconnect(m_pinIn);
    //                 socket_input->disconnect(m_pinOut);
    //             } else {
    //                 socket_input->disconnect(m_pinOut);
    //                 socket_output->disconnect(m_pinIn);
    //             }

    //             return;
    //         }
    //     }
    // }

    auto s_in = m_pinIn->realSocket();
    auto s_out = m_pinOut->realSocket();

    if (s_in == NULL || s_out == NULL) return;

    // bool delete_in = false;
    // bool delete_out = false;

    // s_in->add_delete_callback(this,[&delete_in]() { delete_in = true; });
    // s_out->add_delete_callback(this,[&delete_out]() { delete_out = true; });

    //Try disconnect in->out
    //this may delete the in or out socket
    s_in->disconnect(s_out);
    // if (! delete_in && ! delete_out)
        s_out->disconnect(s_in);

    // if (! delete_in) s_in->del_delete_callback(this);
    // if (! delete_out) s_out->del_delete_callback(this);
}


void LinkGui::notify_connection_to_sockets() {
    if (m_pinIn == NULL || m_pinOut==NULL) return;

    m_pinIn->notify_connected(m_pinOut);
    m_pinOut->notify_connected(m_pinIn);
}

namespace {

bool isInternalProxySocket(BaseSocket* socket) {
    if (!socket) return false;
    auto* external = dynamic_cast<BaseExternalNodePin*>(socket->get_pin());
    return external && socket == external->getInternalSocket();
}

void drawResolvedLink(ed::LinkId id, BaseSocket* a, BaseSocket* b, bool structuralFallback = false) {
    if (!a || !b) return;
    // Only the short segment between a real pin and the *internal* side of an
    // exported proxy is structural/dark. The route between exported pins in the
    // common visible context remains a normal light editable link.
    const bool structural = structuralFallback || isInternalProxySocket(a) || isInternalProxySocket(b);
    const ImVec4 color = structural ? ImVec4(0.04f, 0.04f, 0.04f, 0.76f)
                                    : ImVec4(0.86f, 0.86f, 0.86f, 0.94f);
    const float width = structural ? 1.0f : 1.7f;
    ed::Link(id, a->getId(), b->getId(), color, width);
}

} // namespace

// SOFA wrappers can share a root ContainerContext even when their real
// presentation LCA is a nested TreeRoot. Do not reveal private child-to-child
// data links merely because the enclosing root has been opened as a graph.
bool insideOpenedFrame(const FrameNode* root, const FrameNode* node) {
    for (; node; node = node->parent)
        if (node == root) return true;
    return false;
}

bool presentationInternalLinkAllowed(const FrameNode* a, const FrameNode* b,
                                     bool crossesSofaProxyBoundary) {
    if (!a || !b) return true;
    std::unordered_set<const FrameNode*> first;
    for (auto* node = a; node; node = node->parent) first.insert(node);
    const FrameNode* common = nullptr;
    for (auto* node = b; node; node = node->parent)
        if (first.count(node)) { common = node; break; }
    for (auto* node = common; node; node = node->parent) {
        if (node->forceChildren) break; // opened graph context
        if (!showContainerInternalLinks(node->layout,
                node->expanded && node->childrenVisible(NodeEditor::getActiveProjection()))) {
            // Both resolved endpoints are below this common preview ancestor:
            // this is an internal connection of one TreeView and must never be
            // painted. A promoted public proxy may move an *external* endpoint
            // down to its deepest visible row, but it must not turn a private
            // sibling-to-sibling SOFA/ASSIST link into a visible cable.
            (void)crossesSofaProxyBoundary;
            return false;
        }
    }
    return true;
}

void FrameLink::draw(BaseNodeViewer* view) const {
    visitDrawRoute([view](BaseSocket* socket) {
        return socket && view->hasDrawnPin(socket->getId());
    }, [this, view](BaseSocket* input, BaseSocket* output, bool structural) {
        if (view->registerLinkId(gui->getId()))
            drawResolvedLink(gui->getId(), input, output, structural);
    });
}

void FrameLink::visitDrawRoute(const std::function<bool(BaseSocket*)>& wasDrawn,
    const std::function<void(BaseSocket*, BaseSocket*, bool)>& emit) const {
    if (!gui) return;
    BaseSocket* pinIn = gui->getInputSocket();
    BaseSocket* pinOut = gui->getOutputSocket();
    if (!pinIn || !pinOut) return;
    // Output exports reverse the socket direction for their short internal
    // bridge (proxy input <- real output).  That bridge has no cross-context
    // route to resolve: when both endpoint glyphs are present in the opened
    // context, draw it directly.  Passing it through the ordinary LCA policy
    // incorrectly classified it as a hidden child-to-child cable.
    if (auto* proxy = dynamic_cast<ProxyOutputPin*>(pinIn->get_pin());
        proxy && pinIn == proxy->getInternalSocket()) {
        if (wasDrawn(pinIn) && wasDrawn(pinOut))
            emit(pinIn, pinOut, true);
        return;
    }
    // Keep the short real-output -> exported-output bridge visible while the
    // context itself is open. Its reversed internal socket direction is an
    // implementation detail of ProxyOutputPin; drawResolvedLink() already
    // renders this bridge as a thin structural edge, matching input proxies.
    // Hiding it made output proxies appear disconnected inside GroupNode.
    // A navigation-only SOFA frame has no public model ContainerContext.
    // Show its own data/child links, but do not draw a ghost cable to
    // invisible siblings outside the focused subgraph.
    auto* graph = NodeEditor::getActiveFrameGraph();
    const SofaResolvedLinkRoute route = graph
        ? graph->resolveSofaLinkRoute(*this) : SofaResolvedLinkRoute{};
    const FrameNode* visualInput = graph ? route.visibleInput
                                         : (input ? input->ownerNode : nullptr);
    const FrameNode* visualOutput = graph ? route.visibleOutput
                                          : (output ? output->ownerNode : nullptr);
    if (graph && graph->focusResolved() && graph->focusedFrame()) {
        const FrameNode* opened = graph->focusedFrame();
        if (!input || !output ||
            !insideOpenedFrame(opened, visualInput) ||
            !insideOpenedFrame(opened, visualOutput))
            return;
    }
    if (!presentationInternalLinkAllowed(
            visualInput, visualOutput, route.crossesSofaProxyBoundary))
        return;
    // If both logical endpoints are inside a container, their LCA belongs
    // to that container. Internal links (including short structural proxy
    // bridges) are drawn only in an expanded graph. This also suppresses
    // links inside an enclosing preview with nested graph-mode children.
    auto* common = core::RootContext::findLCA(
        pinIn->getContainerContext(), pinOut->getContainerContext());
    for (auto* context = common; context; context = context->getParent()) {
        auto* group = dynamic_cast<core::BaseNodeContext*>(context);
        if (!group) continue;
        const auto policy = contextPresentation(group);
        if (!showContainerInternalLinks(policy.layout, policy.expanded)) {
            // SOFA nodes share a model ContainerContext even when their
            // presentation has folded subtrees. A public proxy crossing that
            // folded boundary must remain drawable in its SOFA preview, but
            // must not bypass unrelated ASSIST Block/Group preview rules.
            auto* model = dynamic_cast<core::BaseNode*>(group);
            auto* frame = model ? NodeEditor::findResolvedNode(model) : nullptr;
            if (!route.crossesSofaProxyBoundary || !frame || !frame->sofaPresentation)
                return;
        }
        // A context opened as its own editor is the top of this canvas.
        // Ancestors outside the canvas must not suppress its graph links.
        if (auto* model = dynamic_cast<core::BaseNode*>(group))
            if (auto* frame = NodeEditor::findResolvedNode(model))
                if (frame->forceChildren) break;
    }

    const bool sameContext = pinIn->getContainerContext() == pinOut->getContainerContext();
    const bool hasSofaProxy = route.input.visibleNode || route.output.visibleNode;

    // Internal connections whose both endpoints fold into the *same* SofaNode
    // must not be drawn back to that node's public interface.
    if (hasSofaProxy && route.input.visibleNode && route.output.visibleNode &&
        route.input.visibleNode == route.output.visibleNode)
        return;

    // Resolve ordinary ASSIST exported sockets once; they remain the default
    // cross-context route. SOFA promoted proxies can override these endpoints
    // only when their actual pin IDs were registered by the node painter.
    auto lca = sameContext ? nullptr : core::RootContext::findLCA(
        pinIn->getContainerContext(), pinOut->getContainerContext());
    BaseSocket* routedIn = lca ? findSocket(pinIn, lca, INPUT) : nullptr;
    BaseSocket* routedOut = lca ? findSocket(pinOut, lca, OUTPUT) : nullptr;
    if (hasSofaProxy && route.crossesSofaProxyBoundary) {
        const auto select = [&](BaseSocket* promoted, BaseSocket* model,
                                BaseSocket* usual) -> BaseSocket* {
            const auto hasGlyph = [&](BaseSocket* socket) {
                ImRect bounds;
                return wasDrawn(socket) && ed::GetPinBounds(socket->getId(), &bounds)
                    && bounds.GetWidth() > 1.5f && bounds.GetHeight() > 1.5f;
            };
            // In an opened graph, a displayed original socket wins over
            // any ancestor proxy. A folded subtree still uses its promoted
            // public proxy because the original has no visible endpoint.
            // A registered 1px fallback anchor is NOT a displayed glyph: it
            // must never steal the cable from the real pin shown in the row.
            if (hasGlyph(model)) return model;
            if (hasGlyph(promoted)) return promoted;
            if (hasGlyph(usual)) return usual;
            if (wasDrawn(promoted)) return promoted;
            if (wasDrawn(usual)) return usual;
            if (wasDrawn(model)) return model;
            return nullptr;
        };
        BaseSocket* visibleIn = select(route.input.inputSocket, pinIn, routedIn);
        BaseSocket* visibleOut = select(route.output.outputSocket, pinOut, routedOut);
        // Do not draw ghost links to pruned descendants or hidden pins.
        if (!visibleIn || !visibleOut || visibleIn == visibleOut) return;
        emit(visibleIn, visibleOut, false);
        return;
    }

    // Preserve the historical path for links not redirected by a folded
    // SofaNode. In particular, existing SofaRoot and ASSIST group links do
    // not change their context or proxy routing.
    if (sameContext) {
        emit(pinIn, pinOut, false);
        return;
    }
    if (lca) {
        if (routedIn && routedOut) {
            emit(routedIn, routedOut, false);
        }
        return;
    }
    emit(pinIn, pinOut, true);
}


} // namespace assist::visual
