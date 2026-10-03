#include <assist/visual/drawing/Links.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/ExportedPins.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/EditorFrameGraph.h>

namespace assist::visual {

LinkGui::LinkGui(BaseSocket * in,BaseSocket * out)
    : m_linkID(this)
    , m_pinIn(in)
    , m_pinOut(out)
    , m_width(2.0)
    , m_color(1,1,1,1)
{}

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

// template<typename T, typename = std::enable_if<std::is_same_v<T, core::InputProxy> || std::is_same_v<T, core::OutputProxy>, std::true_type>>
static BaseSocket * findSocket(BaseSocket* socket, core::ContainerContext * lca, SocketType type) {
    if (socket== NULL) return NULL;

    auto context = socket->getContainerContext();
    if (context == lca) return socket;

    while (context && context->getParent() && context->getParent() != lca)
        context = context->getParent();

    auto n_ctx = dynamic_cast<core::BaseNodeContext*>(context);
    if (n_ctx == NULL) return NULL;
    return findSocketInContext(socket,n_ctx,type);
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

void FrameLink::draw(BaseNodeViewer * view) const {
    if (!gui) return;
    BaseSocket* pinIn = gui->getInputSocket();
    BaseSocket* pinOut = gui->getOutputSocket();
    if (!pinIn || !pinOut) return;
    ed::LinkId id = gui->getId();
    if (!view->registerLinkId(id)) return;

    if (pinIn->getContainerContext() == pinOut->getContainerContext()) {
        drawResolvedLink(id, pinIn, pinOut);
        return;
    }

    // Cross-context logical links are represented at the lowest common visible
    // context by their external proxy sockets. That *visible route* is a normal
    // light link. Separate LinkGui objects owned by each proxy draw the short
    // internal bridge and are detected as structural by isInternalProxySocket().
    auto lca = core::RootContext::findLCA(pinIn->getContainerContext(), pinOut->getContainerContext());
    if (lca) {
        BaseSocket* socketInput = findSocket(pinIn, lca, INPUT);
        BaseSocket* socketOutput = findSocket(pinOut, lca, OUTPUT);
        if (socketInput && socketOutput) {
            drawResolvedLink(id, socketInput, socketOutput);
            return;
        }
    }

    // If proxy resolution fails, keep the unresolved cross-context segment
    // discreet rather than presenting it as ordinary editable wiring.
    drawResolvedLink(id, pinIn, pinOut, true);
}


} // namespace assist::visual
