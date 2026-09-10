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

void FrameLink::draw(BaseNodeViewer * view) const {
    if (!gui) return;
    BaseSocket* pinIn = gui->getInputSocket();
    BaseSocket* pinOut = gui->getOutputSocket();
    if (!pinIn || !pinOut) return;
    ed::LinkId id = gui->getId();
    if (!view->registerLinkId(id)) return;
    ImVec4 color = gui->getColor();
    float width = gui->getWidth();

    if (pinIn->getContainerContext() == pinOut->getContainerContext()) {
        ed::Link(id,pinIn->getId(),pinOut->getId(), color, width);
    } else {
        auto lca = core::RootContext::findLCA(pinIn->getContainerContext(),pinOut->getContainerContext());
        if (lca) {
            auto socket_input = findSocket(pinIn, lca, INPUT);
            auto socket_output = findSocket(pinOut,lca, OUTPUT);

            if (socket_input && socket_output) {
                ed::Link(id,socket_input->getId(),socket_output->getId(),color, width);
                return;
            }
        }
        ed::Link(id,pinIn->getId(),pinOut->getId(),ImColor(0,0,0), width);
    }


//    ax::NodeEditor::Detail::Link * link = fw->getNodeEditor()->FindLink(m_linkID);
//    if (! link) return;

//    auto in = fw->getNodeEditor()->FindPin(m_pinIn->getId());
//    auto out = fw->getNodeEditor()->FindPin(m_pinOut->getId());

//    if (in == NULL) return;
//    if (out == NULL) return;

//    ImVec2 m_Start = in->m_Bounds.Min;
//    ImVec2 m_End   = out->m_Bounds.Min;

//    if (m_Start.x < m_End.x) {
//        float max_dist = 500;
//        float max_force = 5;
//        float v = std::min(m_End.x - m_Start.x,max_dist)/max_dist;
//        link->m_StartPin->m_Dir = link->m_StartPin->m_Dir * (1.0-v) + ImVec2(-max_force,0) * v;
//        link->m_EndPin->m_Dir = link->m_EndPin->m_Dir * (1.0-v) + ImVec2(max_force,0)*v;
//    }

    // if (fw->get_show_flow()) {
    //     unsigned nb_in = m_pinIn->getNbEvent();
    //     unsigned nb_out = m_pinOut->getNbEvent();

    //     if (m_in_flow != nb_in) {
    //         m_in_flow = nb_in;
    //         ed::Flow(m_linkID,ax::NodeEditor::FlowDirection::Forward);
    //     }

    //     if (m_out_flow != nb_out) {
    //         m_out_flow = nb_out;
    //         ed::Flow(m_linkID,ax::NodeEditor::FlowDirection::Backward);
    //     }
    // }
}

}
