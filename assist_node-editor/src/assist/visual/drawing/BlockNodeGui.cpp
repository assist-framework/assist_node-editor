#include <assist/visual/drawing/BlockNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/BlockPositionFactory.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/drawing/ExportedPins.h>

namespace assist::visual {

void BlockNodeGui::drawTreeMenu(NodeView * ) {
    if(!m_node) return;
    TreeViewFactory::invoke(m_node);
}

void BlockNodeGui::deleteNode() {
    m_node->setContainerContext(NULL);
}


void BlockNodeGui::menuAction(NodeView * /*fw*/) {
    // if (ImGui::BeginPopup("Node Menu")) {
    //     ImGui::Text("%s",m_node.lock()->getName().c_str());
    //     ImGui::Separator();

    //     ActionMenuFactory::draw_as_tree(m_node);

    //     ImGui::EndPopup();
    // }
}



void BlockNodeGui::doubleClickAction(NodeView * /*fw*/) {
// //    if (isExpanded()) group();
// //    else expand();
//     auto backend = core::Context::getRootContext()->internalData().get_or_create<visual::Backend>();
//     BaseWidget::SPtr widget(new WidgetNodeConfig(getNode()));
//     backend->getActiveWindow()->addPopupWidget(widget,getNode().lock()->getName());
}

// void BlockNodeGui::resizeAction(NodeView * /*fw*/) {
//    ImGuiIO& io = ImGui::GetIO();

//    auto it=m_params.find(fw->getContextId());
//    if (it == m_params.cend()) return;
//    ContextParam & params = it->second;

//    Vec2d & pos = params.position;
//    Vec2d & size = params.size;
//    ImVec2 mouse_pos = ed::ScreenToCanvas(ImGui::GetMousePos());

//    if (m_click_time!=io.MouseClickedTime[0]) {
//        ImVec2 mouse_click_pos = ed::ScreenToCanvas(io.MouseClickedPos[0]);
//        const int CLICK_THRESHOLD = 5;

//        ed::NodeId resize_id(&m_resize);
//        ImVec2 nodePos = ed::GetNodePosition(resize_id);
//        ImVec2 nodeSize = ed::GetNodeSize(resize_id);

//        m_resizing[0] = fabs(mouse_click_pos[0]-nodePos[0])<CLICK_THRESHOLD;
//        m_resizing[1] = fabs(mouse_click_pos[1]-nodePos[1])<CLICK_THRESHOLD;
//        m_resizing[2] = fabs(mouse_click_pos[0]-(nodePos[0]+nodeSize[0]))<CLICK_THRESHOLD;
//        m_resizing[3] = fabs(mouse_click_pos[1]-(nodePos[1]+nodeSize[1]))<CLICK_THRESHOLD;
//        m_click_time = io.MouseClickedTime[0];
//    }

//    if (m_resizing[0]) {
//        size[0] = pos[0] - mouse_pos[0]  + size[0];
//        pos = Vec2d(mouse_pos[0],pos[1]);
//    }

//    if (m_resizing[1]) {
//        size[1] = pos[1] - mouse_pos[1] + size[1];
//        pos = Vec2d(pos[0],mouse_pos[1]);
//    }

//    if (m_resizing[2]) {
//        size[0] = mouse_pos[0] - pos[0];
//    }

//    if (m_resizing[3]) {
//        size[1] = mouse_pos[1] - pos[1];
//    }

//    if (size[0] < m_minimum_size[0]) size[0] = m_minimum_size[0];
//    if (size[1] < m_minimum_size[1]) size[1] = m_minimum_size[1];
// }

void BlockNodeGui::fit_size_to_childs(NodeView * fw) {
    ContextParam & node_param = m_params[fw->getContextId()];
    Vec2d g_pos = node_param.position;
    Vec2d max_pos = node_param.position;

    // node_param.size = m_header_size;

    auto model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;

        auto pos = gui->getPosition(fw->getContextId());
        auto sz = gui->getSize(fw->getContextId());

        if (g_pos[0]>pos[0]-10) g_pos[0] = pos[0]-10;
        if (g_pos[1]>pos[1]-m_header_size[1]-15) g_pos[1] = pos[1] - m_header_size[1] -15;
        if (max_pos[0] < pos[0]+sz[0]+15) max_pos[0] = pos[0]+sz[0]+15;
        if (max_pos[1] < pos[1]+sz[1]+15) max_pos[1] = pos[1]+sz[1]+15;
    }

    node_param.position = g_pos;
    if (isExpanded()) node_param.size = max_pos - g_pos;

    if (node_param.size[0] < m_header_size[0]) node_param.size[0] = m_header_size[0];
    if (node_param.size[1] < m_header_size[1]) node_param.size[1] = m_header_size[1];
}

void BlockNodeGui::translate(const std::string & cid,const Vec2d & t) {
    auto & params = m_params[cid];
    params.position += t;

    auto model_grouped_nodes = getChilds();
    for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
        auto gui = *it;
        gui->translate(cid,t);
    }

}

Vec4f BlockNodeGui::getColor(NodeView * fw) {
    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) {
            return it->second;
        }
    }

    return fw->get_block_color();
}

void BlockNodeGui::draw(NodeView * fw) {
    // if(!isExpanded()) {
    //     GeneralNodeGui::do_draw(fw);
    //     return;
    // }

    Vec4f c = (fw->getGroupingGroup() == this) ? Vec4f(0, 0, 1.0, 0.9) : getColor(fw);
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
    // ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0);

    ContextParam & node_param = m_params[fw->getContextId()];

    ed::BeginNode(getId());

    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));

    ImVec2 posc = ImGui::GetCursorPos();
    // ImGui::Dummy(ImVec2(node_param.size[0]-size_padding_x(),0));
    // ImGui::SetCursorPos(posc);

    m_header_size[0] = drawHeader(node_param.size[0]) + 30 + size_padding_x();
    m_header_size[1] = ImGui::GetCursorPosY() - posc.y + size_padding_y();

    if(!isExpanded()) {
        node_param.size[0] = m_header_size[0];
        node_param.size[1] = m_header_size[1];

        ImGui::Spacing();
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0]-size_padding_x(), 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        float y = ImGui::GetCursorPosY();
        for (auto & in : m_node->getInputs()) {
            auto pin = NodeEditor::toPinGui(in.get());
            pin->draw(fw,0);
        }

        ImGui::SetCursorPosY(y);
        for (auto & out : m_node->getOutputs()) {
            auto pin = NodeEditor::toPinGui(out.get());
            pin->draw(fw,m_header_size[0]-40);
        }

        ImGui::Dummy(ImVec2(0,0));
    } else {
        fit_size_to_childs(fw);
        ImGui::Dummy(ImVec2(node_param.size[0]-size_padding_x(),0));
    }

    ed::EndNode();

    // ImGui::PopStyleVar();
    ed::PopStyleColor();

    // ImGui::Spacing();
    // ImGui::GetWindowDrawList()->AddRectFilled(
    //         ImGui::GetCursorScreenPos(),
    //         ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0]-size_padding_x(), 0),
    //         ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    // ImGui::Dummy(ImVec2(node_param.size[0]-size_padding_x(),node_param.size[1]-m_header_size[1]));

    if(isExpanded()) {


        ImVec2 p0 = ImVec2(node_param.position[0],node_param.position[1]);
        ImVec2 p1 = p0 + ImVec2(node_param.size[0],node_param.size[1]);
        ImGui::GetWindowDrawList()->AddRectFilled(
            p0,p1,
            ImColor(c[0],c[1],c[2],0.2), ImGui::GetTextLineHeight() * 1.0,ImDrawFlags_RoundCornersAll);

        show_nodes(fw);
        drawExportedFakeNodes(fw);
    }
}


void BlockNodeGui::drawExportedFakeNodes(NodeView* fw) {
    ContextParam & node_param = m_params[fw->getContextId()];
    float x0 = node_param.position[0] + size_padding_x(); // bord gauche du groupe
    float y0 = node_param.position[1] + m_header_size[1] + 5; // juste sous le header

    float spacing_y = 25.0f; // espace vertical entre les nœuds

    // --- Inputs exportés (à gauche) ---
    float y = y0;
    for (auto& in : m_node->getInputs()) {
        auto real_pin = NodeEditor::toPinGui<BaseExportedPin>(in.get());
        if (real_pin) real_pin->draw_expanded(fw,x0,y);
        y += spacing_y;
    }

    // --- Outputs exportés (à droite) ---
    y = y0;
    for (auto& out : m_node->getOutputs()) {
        auto real_pin = NodeEditor::toPinGui<BaseExportedPin>(out.get());
        if (real_pin) real_pin->draw_expanded(fw,x0+node_param.size[0]-55,y);
        y += spacing_y;
    }
}

BlockNodeGui * BlockNodeGui::can_group(const std::string & cid, ax::NodeEditor::NodeId id,  NodeView * fw) {
    if (! isInContext(cid)) return NULL;
    if (getId() == id) return NULL;

    ContextParam & node_param = m_params[fw->getContextId()];

    auto pos = ed::ScreenToCanvas(ImGui::GetMousePos());
    auto g_pos = ImVec2(node_param.position[0],node_param.position[1]);
    auto g_sz = ImVec2(node_param.size[0],node_param.size[1]);

    if (pos[0]<g_pos.x) return NULL;
    if (pos[0]>g_pos.x+g_sz.x) return NULL;
    if (pos[1]<g_pos.y) return NULL;
    if (pos[1]>g_pos.y+g_sz.y) return NULL;

    auto c = getChilds();
    for (auto it=c.cbegin();it!=c.cend();it++) {
        if (BlockNodeGui * g = dynamic_cast<BlockNodeGui*>(*it)) {
            auto res = g->can_group(cid,id,fw);
            if (res) return res;
        }
    }

    return this;
}


std::vector<BaseNodeGui *> BlockNodeGui::getChilds() {
    std::vector<BaseNodeGui *> res;

    const auto & nodes = m_node->getNodes();
    for (auto it=nodes.cbegin();it!=nodes.cend();it++) {
        auto gui = NodeEditor::toGui((*it).get());
        if (gui==NULL) continue;

        res.push_back(gui);
    }

    return res;
}

void BlockNodeGui::show_nodes(NodeView * fw) {
    auto z_group = ed::GetNodeZPosition(getId());

    // float y_offset = 0;

    for (auto blockNode : m_node->getNodes()) {
        auto gui = NodeEditor::toGui(blockNode.get());
        // bool has_registered_position = false;

        // if (fw->getContextId().empty() || gui->isInContext(fw->getContextId())) {
            ed::SetNodeZPosition(gui->getId(),z_group+1);
            
            auto c = this->getColor(fw);
            ed::PushStyleColor(ed::StyleColor_NodeBorder, ImVec4(c[0],c[1],c[2],255));
            ed::PushStyleVar(ed::StyleVar_NodeBorderWidth,3);
            gui->draw(fw);
            ed::PopStyleColor();
            ed::PopStyleVar();

        // }
        // if(!has_registered_position)
            // y_offset += gui->getContextParams()[fw->getContextId()].size[1] + 20;
    }
}

void BlockNodeGui::get_links(std::vector<LinkGui*> & links) {
    auto model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;
        gui->get_links(links);
    }
}


// void BlockNodeGui::drawPins(NodeView * fw, float sz) {
//     ContextParam & node_param = m_params[fw->getContextId()];

//     float initY = ImGui::GetCursorPosY();
//     ImGui::Dummy(ImVec2(0,0));

//     float sz_in = 0;
//     for(core::BlockNode::BlockInput * input : m_node->getInputs()) {
//         auto gui = NodeEditor::toPinGui<BlockInputPin>(input);
//         if(!gui) continue;

//         gui->draw(fw, sz);
//         ImGui::SameLine(0);

//         ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (PIN_ICON_SIZE - ImGui::CalcTextSize(input->getName()).y)/2);
//         ImGui::Text("%s", input->getName());

//         sz_in = std::max(sz_in, PIN_ICON_SIZE + ImGui::CalcTextSize(input->getName()).x + 30);
//     }

//     float py = ImGui::GetCursorPosY() - initY;
//     ImGui::SetCursorPosY(initY);
//     ImGui::Dummy(ImVec2(0,0));

//     float sz_out = 0;
//     for(core::BlockNode::BlockOutput * output : m_node->getOutputs()) {
//         auto gui = NodeEditor::toPinGui<BlockOutputPin>(output);
//         if(!gui) continue;

//         float px = ImGui::GetCursorPosX();
//         float py = ImGui::GetCursorPosY();
//         float width = PIN_ICON_SIZE + ImGui::CalcTextSize(output->getName()).x + 30;

//         ImGui::SetCursorPosX(px + node_param.size[0] - width);
//         ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (PIN_ICON_SIZE - ImGui::CalcTextSize(output->getName()).y)/2);
//         ImGui::Text("%s", output->getName());
//         ImGui::SameLine(0);
//         ImGui::SetCursorPosY(py);
//         gui->draw(fw, sz);

//         sz_out = std::max(sz_out, width);
//     }

//     node_param.size[0] = std::max(m_header_size[0], (double)sz_in + sz_out);
//     node_param.size[1] = m_header_size[1] + std::max(ImGui::GetCursorPosY() - initY, py);
// }

float BlockNodeGui::drawHeader(float size) {
    return doDrawHeader(size, getName(), m_node->getClassName().c_str());
//     double name_size = ImGui::CalcTextSize(m_node->getName()).x;
//     std::string taskType = m_node->getClassName();
//     double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

//     double posx = ImGui::GetCursorPosX();
//     ImGui::PushID(&is_expanded);
//     if (isExpanded()) {
//         if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Down)) group();
//     } else {
//         if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right)) expand();
//     }
//     ImGui::PopID();

//     ImGui::SameLine();

//     ImGui::SetCursorPosX(posx + (size - name_size) * 0.5);
//     ImGui::TextUnformatted(m_node->getName());

//     ImGui::SetCursorPosX(posx + (size - class_template_size) * 0.5);
//     ImGui::TextUnformatted(taskType.c_str());

//     return std::max(name_size,class_template_size);
}

}
