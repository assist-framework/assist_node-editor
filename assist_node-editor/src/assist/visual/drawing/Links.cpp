#include "assist/visual/drawing/Links.h"
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>

namespace assist::visual {

LinkGui::LinkGui(BaseSocket * in,BaseSocket * out)
    : m_linkID(this)
    , m_pinIn(in)
    , m_pinOut(out)
{}

void LinkGui::disconnect() {
    if (m_pinIn == NULL || m_pinOut==NULL) return;

    m_pinIn->disconnect(m_pinOut);
    m_pinOut->disconnect(m_pinIn);

    m_pinIn = NULL;
    m_pinOut = NULL;
}

void LinkGui::notify_connection_to_sockets() {
    m_pinIn->notify_connected(m_pinOut);
    m_pinOut->notify_connected(m_pinIn);
}

static BaseSocket * findSocket(core::BaseConnectable* c, SocketType type) {
    if (c == NULL) return NULL;

    if (auto pin = NodeEditor::toPinGui(c)) {
        if (type == INPUT) {
            for (auto s : pin->input_sockets()) {
                if (s->type() == type) return s;
            }
        } else {
            for (auto s : pin->output_sockets()) {
                if (s->type() == type) return s;
            }
        }
    }

    return NULL;
}

static BaseSocket* resolveUpInput(core::BaseConnectable* start,core::ContainerContext* target) {
    core::BaseConnectable* current = start;
    if (!current) return nullptr;

    core::ContainerContext* ctx = start->getConnectableOwner()->getContainerContext();

    while (ctx && ctx != target) {
        if (auto node_ctx = dynamic_cast<core::BaseNodeContext*>(ctx)) {
            current = node_ctx->exportInput(current);
            if (!current) return nullptr;
            ctx = ctx->getParent();
        } else {// autorisé au root
            return findSocket(current,INPUT);
        }
    }

    return findSocket(current,INPUT);
}

static BaseSocket* resolveUpOutput(core::BaseConnectable* start,core::ContainerContext* target) {
    core::BaseConnectable* current = start;
    if (!current) return nullptr;

    core::ContainerContext* ctx = start->getConnectableOwner()->getContainerContext();

    while (ctx && ctx != target) {
        if (auto node_ctx = dynamic_cast<core::BaseNodeContext*>(ctx)) {
            current = node_ctx->exportOutput(current);
            if (!current) return nullptr;
            ctx = ctx->getParent();
        } else {// autorisé au root
            return findSocket(current,OUTPUT);
        }
    }

    return findSocket(current,OUTPUT);
}

void LinkGui::draw_link(NodeView * /*fw*/) {
    if (m_pinIn == NULL || m_pinOut==NULL) return;

    if (m_pinIn->getContainerContext() == m_pinOut->getContainerContext()) {
        ImColor color_link(255,255,255);
        ed::Link(m_linkID,m_pinIn->getId(),m_pinOut->getId(),color_link, 2.0f);
    } else {
        auto common_ctx = core::Context::findLCA(m_pinIn->getContainerContext(),m_pinOut->getContainerContext());

        auto socket_input = resolveUpInput(m_pinIn->getConnectable(),common_ctx);
        auto socket_output = resolveUpOutput(m_pinOut->getConnectable(),common_ctx);

        if (socket_input && socket_output)
            ed::Link(m_linkID,socket_input->getId(),socket_output->getId(),ImColor(0,255,0), 2.0f);
        else
            ed::Link(m_linkID,m_pinIn->getId(),m_pinOut->getId(),ImColor(255,0,0), 2.0f);
        // return;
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

