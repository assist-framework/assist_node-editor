#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>

namespace assist::visual {


void LinkGui::disconnect() {
    auto pin_in = m_pinIn.lock();
    if (pin_in == NULL) return;
    auto pin_out = m_pinOut.lock();
    if (pin_out == NULL) return;

    pin_in->disconnect(pin_out.get());
    pin_out->disconnect(pin_in.get());
}

void LinkGui::draw_link(NodeView * fw) {
    ImColor color_link(255,255,255);

    auto pin_in = m_pinIn.lock();
    if (pin_in == NULL) return;
    auto pin_out = m_pinOut.lock();
    if (pin_out == NULL) return;

    ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);

    ax::NodeEditor::Detail::Link * link = fw->getNodeEditor()->FindLink(m_linkID);

    auto in = fw->getNodeEditor()->FindPin(pin_in->getId());
    auto out = fw->getNodeEditor()->FindPin(pin_out->getId());

    if (in == NULL) return;
    if (out == NULL) return;

    ImVec2 m_Start = in->m_Bounds.Min;
    ImVec2 m_End   = out->m_Bounds.Min;

    if (m_Start.x < m_End.x) {
        float max_dist = 500;
        float max_force = 5;
        float v = std::min(m_End.x - m_Start.x,max_dist)/max_dist;
        link->m_StartPin->m_Dir = link->m_StartPin->m_Dir * (1.0-v) + ImVec2(-max_force,0) * v;
        link->m_EndPin->m_Dir = link->m_EndPin->m_Dir * (1.0-v) + ImVec2(max_force,0)*v;
    }

    if (fw->get_show_flow()) {
        auto base_c_in = pin_in->getBaseConnectable(INPUT);
        if (base_c_in == NULL) return;
        auto base_c_out = pin_out->getBaseConnectable(OUTPUT);
        if (base_c_out == NULL) return;

        unsigned nb_in = base_c_in->getNbEvent();
        unsigned nb_out = base_c_out->getNbEvent();

        if (m_in_flow != nb_in) {
            m_in_flow = nb_in;
            ed::Flow(m_linkID,ax::NodeEditor::FlowDirection::Forward);
        }

        if (m_out_flow != nb_out) {
            m_out_flow = nb_out;
            ed::Flow(m_linkID,ax::NodeEditor::FlowDirection::Backward);
        }
    }
}


void addPinInput(NodePinGui* p) {
    m_pin_in.insert(p);
}

void addPinOut(NodePinGui*p) {
    m_pin_out.insert(p);
}

}

