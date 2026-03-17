#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/visual/drawing/ExportedPins.h>

namespace assist::visual {

ContextNodeGui::ContextNodeGui(core::BaseNode * node)
    : GeneralNodeGui(node)
    , m_context(dynamic_cast<core::BaseNodeContext*>(node))
{}

void ContextNodeGui::draw(NodeView* fw) {
    Vec4f c = (fw->getGroupingGroup() == this) ? Vec4f(0, 1.0, 0, 0.9) : getColor(fw);
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));

    ContextParam & node_param = p_params.beginEdit();

    ed::BeginNode(getId());

    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));

    ImVec2 posc = ImGui::GetCursorPos();

    m_header_size[0] = drawHeader(node_param.size[0]) + 30 + size_padding_x();
    m_header_size[1] = ImGui::GetCursorPosY() - posc.y + size_padding_y();

    if (!isExpanded()) {
        draw_external_pins(fw);
        node_param.size = { m_header_size[0], m_header_size[1]};
    } else {
        if (! ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            fit_size_to_childs(fw);
        }
        ImGui::Dummy(ImVec2(node_param.size[0]-size_padding_x(),0));
    }

    ImVec2 p0 = ImVec2(node_param.position[0],node_param.position[1]);
    ImVec2 p1 = p0 + ImVec2(node_param.size[0],node_param.size[1]);
    ImGui::GetWindowDrawList()->AddRectFilled(
                p0,p1,
                ImColor(c[0],c[1],c[2],0.2), ImGui::GetTextLineHeight() * 1.0,ImDrawFlags_RoundCornersAll);

    ed::EndNode();

    ed::PopStyleColor();

    if (isExpanded()) {
        draw_nodes(fw, p_params.getValue().position + Vec2d(0, m_header_size[1]));
        drawExportedFakeNodes(fw);
    }

    p_params.endEdit();
}

void ContextNodeGui::draw_nodes(NodeView * fw, Vec2d offset)
{
    auto z_group = ed::GetNodeZPosition(getId());

    for (auto n : m_context->getNodes()) {
        auto gui = NodeEditor::toGui(n);
        if (!gui)  continue;

        ed::SetNodeZPosition(gui->getId(),z_group+1);

        auto c = this->getColor(fw);
        ed::PushStyleColor(ed::StyleColor_NodeBorder, ImVec4(c[0],c[1],c[2],255));
        ed::PushStyleVar(ed::StyleVar_NodeBorderWidth,3);
        gui->translate(offset);
        gui->draw(fw);
        gui->translate(-offset);
        ed::PopStyleColor();
        ed::PopStyleVar();
    }
}

void ContextNodeGui::draw_external_pins(NodeView * fw) {
    ContextParam const& node_param = p_params.getValue();


    auto p = ImGui::GetCursorPos();
    for (auto node : m_context->inputProxies()) {
        auto pin = NodeEditor::toPinGui<ExportedPinInput>(node);
        if (pin) pin->draw(fw,0);
    }

    ImGui::SetCursorPosY(p.y);
    for (auto node : m_context->outputProxies()) {
        auto pin = NodeEditor::toPinGui<ExportedPinOutput>(node);
        if (pin) pin->draw(fw,node_param.size[0]-55);
    }
    ImGui::Dummy(ImVec2(0,0));
}

void ContextNodeGui::drawExportedFakeNodes(NodeView* fw) {
    // if (!isExpanded()) return;

    ContextParam const& node_param = p_params.getValue();
    float x0 = node_param.position[0] + size_padding_x(); // bord gauche du groupe
    float y0 = node_param.position[1] + m_header_size[1] + 5; // juste sous le header

    float spacing_y = 25.0f; // espace vertical entre les nœuds

    float y = y0;
    for (auto node : m_context->inputProxies()) {
        auto pin = NodeEditor::toPinGui<ExportedPinInput>(node);
        if (pin) pin->draw_expanded(fw,x0,y);
        y += spacing_y;
    }

    y = y0;
    for (auto node : m_context->outputProxies()) {
        auto pin = NodeEditor::toPinGui<ExportedPinOutput>(node);
        if (pin) pin->draw_expanded(fw,x0+node_param.size[0]-55,y);
        y += spacing_y;
    }
}


void ContextNodeGui::fit_size_to_childs(NodeView * /*fw*/) {
    ContextParam & node_param = p_params.beginEdit();
    Vec2d min_pos = node_param.position;
    Vec2d max_pos = node_param.position + node_param.size;

    // node_param.size = m_header_size;

    float border_left = /*ed::GetNodeSize(m_input.getId()).x + */size_padding_x() + 40;
    float border_right = /*ed::GetNodeSize(m_output.getId()).x + */size_padding_x() + 40;

    for (auto child : m_context->getNodes()) {
        auto gui = NodeEditor::toGui(child);
        if (! gui) continue;

        auto pos = gui->getPosition();
        auto sz = gui->getSize();

        if(pos[0] < border_left) min_pos[0] -= border_left - pos[0];
        if(pos[1] < m_header_size[1] + 15) min_pos[1] -= m_header_size[1] + 15 - pos[1];
        if(pos[0]+sz[0] + border_right > max_pos[0]) max_pos[0] = pos[0] + sz[0] + border_right;
        if(pos[1]+sz[1] + 15 > max_pos[1]) max_pos[1] = pos[1] + sz[1] + 15;
        // if (g_pos[0]>pos[0]-border_left) g_pos[0] = pos[0]-border_left;
        // if (g_pos[1]>pos[1]-m_header_size[1]-15) g_pos[1] = pos[1] - m_header_size[1] -15;
        // if (max_pos[0] < pos[0]+sz[0]+border_right) max_pos[0] = pos[0]+sz[0]+border_right;
        // if (max_pos[1] < pos[1]+sz[1]+15) max_pos[1] = pos[1]+sz[1]+15;

        gui->translate({border_left - pos[0], m_header_size[1] + 15 - pos[1]});
    }

    node_param.position = min_pos;
    if (isExpanded()) node_param.size = max_pos - min_pos;
    // node_param.size[0] += 40;

    if (node_param.size[0] < m_header_size[0]) node_param.size[0] = m_header_size[0];
    if (node_param.size[1] < m_header_size[1]) node_param.size[1] = m_header_size[1];

    p_params.endEdit();
}

} // namespace assist::visual