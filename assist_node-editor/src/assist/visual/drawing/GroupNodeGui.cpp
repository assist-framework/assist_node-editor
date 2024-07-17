#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>

namespace assist::visual {

void GroupNodeGui::menuAction(NodeView * /*fw*/) {
    if (ImGui::BeginPopup("Node Menu")) {
        ImGui::Text("%s",m_node.lock()->getName().c_str());
        ImGui::Separator();

        auto w = ActionMenuFactory::draw_as_tree(m_node);
        if (w && MainWindow::getActiveWindow()) {
            MainWindow::getActiveWindow()->addPopupWidget(w);
        }

        ImGui::EndPopup();
    }
}

void GroupNodeGui::update_links() {
    auto node = m_node.lock();
    if (!node) return;

    for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
        core::BaseParameter::SPtr param = *it;
        ParamInPin::SPtr pin_in = param->internalData().get_or_create<ParamInPin,ParamInPin>(param,this);
        pin_in->update_links();

        ParamOutPin::SPtr pin_out = param->internalData().get_or_create<ParamOutPin,ParamOutPin>(param,this);
        pin_out->update_links();
    }
}

void GroupNodeGui::doubleClickAction(NodeView * /*fw*/) {
    if (isExpanded()) group();
    else expand();
}

void GroupNodeGui::resizeAction(NodeView * fw) {
    ImGuiIO& io = ImGui::GetIO();

    auto it=m_params.find(fw->getContextId());
    if (it == m_params.cend()) return;
    ContextParam & params = it->second;

    Vec2d & pos = params.position;
    Vec2d & size = params.size;
    ImVec2 mouse_pos = ed::ScreenToCanvas(ImGui::GetMousePos());

    if (m_click_time!=io.MouseClickedTime[0]) {
        ImVec2 mouse_click_pos = ed::ScreenToCanvas(io.MouseClickedPos[0]);
        const int CLICK_THRESHOLD = 5;

        ed::NodeId resize_id(&m_resize);
        ImVec2 nodePos = ed::GetNodePosition(resize_id);
        ImVec2 nodeSize = ed::GetNodeSize(resize_id);

        m_resizing[0] = fabs(mouse_click_pos[0]-nodePos[0])<CLICK_THRESHOLD;
        m_resizing[1] = fabs(mouse_click_pos[1]-nodePos[1])<CLICK_THRESHOLD;
        m_resizing[2] = fabs(mouse_click_pos[0]-(nodePos[0]+nodeSize[0]))<CLICK_THRESHOLD;
        m_resizing[3] = fabs(mouse_click_pos[1]-(nodePos[1]+nodeSize[1]))<CLICK_THRESHOLD;
        m_click_time = io.MouseClickedTime[0];
    }

    if (m_resizing[0]) {
        size[0] = pos[0] - mouse_pos[0]  + size[0];
        pos = Vec2d(mouse_pos[0],pos[1]);
    }

    if (m_resizing[1]) {
        size[1] = pos[1] - mouse_pos[1] + size[1];
        pos = Vec2d(pos[0],mouse_pos[1]);
    }

    if (m_resizing[2]) {
        size[0] = mouse_pos[0] - pos[0];
    }

    if (m_resizing[3]) {
        size[1] = mouse_pos[1] - pos[1];
    }

    if (size[0] < m_minimum_size[0]) size[0] = m_minimum_size[0];
    if (size[1] < m_minimum_size[1]) size[1] = m_minimum_size[1];
}

void GroupNodeGui::fit_size_to_childs(NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;



    std::set<NodeActionGui*> draging;
    auto action = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetCurrentAction();
    if (action != NULL) {
        if (ax::NodeEditor::Detail::DragAction * a = action->AsDrag()) {
            for (unsigned i=0;i<a->m_Objects.size();i++) {
                draging.insert(a->m_Objects[i]->ID().AsPointer<NodeActionGui>());
            }
        }
    }

    ContextParam & node_param = m_params[fw->getContextId()];
    Vec2d g_pos = node_param.position;
    g_pos[1] += node_param.header_size[1];

    Vec2d maxsz(0,0);
    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = BaseNodeGui::get_or_create(*it);
        if (gui==NULL) continue;

        NodeActionGui * action = dynamic_cast<NodeActionGui*>(gui.get());
        auto act = draging.find(action);
        if(act!=draging.cend()) continue;

        auto pos = gui->getPosition(fw->getContextId());
        auto sz = gui->getSize(fw->getContextId());

        if (pos[0]<g_pos[0] || pos[1]<g_pos[1]) {
            if (pos[0]<g_pos[0]) pos[0] = g_pos[0];
            if (pos[1]<g_pos[1]) pos[1] = g_pos[1];
            gui->setPosition(fw->getContextId(),pos);
        }

        if (maxsz[0] < pos[0]+sz[0]-g_pos[0]) maxsz[0] = pos[0]+sz[0]-g_pos[0];
        if (maxsz[1] < pos[1]+sz[1]-g_pos[1]) maxsz[1] = pos[1]+sz[1]-g_pos[1];
    }

    if (maxsz[0]>node_param.size[0]) node_param.size[0] = maxsz[0];
    if (maxsz[1]>node_param.size[1]-node_param.header_size[1]) node_param.size[1] = maxsz[1]+node_param.header_size[1];
}

void GroupNodeGui::translate(const std::string & cid,const Vec2d & t) {
    m_params[cid].position += t;

    auto node = m_node.lock();
    if (!node) return;
    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());
//    Vec2d t = Vec2d(pos.x,pos.y) - prev_pos;

    for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
        auto gui = BaseNodeGui::get_or_create((*it));
        if (gui==NULL) continue;
        gui->translate(cid,t);
    }
}

void GroupNodeGui::dragAction(NodeView * fw) {
    auto prev_pos = getPosition(fw->getContextId());
    auto pos = ed::GetNodePosition(getId());

    translate(fw->getContextId(), Vec2d(pos.x,pos.y) - prev_pos);

//    setPosition(cid,pos.x,pos.y);
//    auto node = m_node.lock();
//    if (!node) return;
//    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());
//    Vec2d t = Vec2d(pos.x,pos.y) - prev_pos;

//    for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
//        auto gui = BaseNodeGui::get_or_create((*it));
//        if (gui==NULL) continue;
//        gui->translate(cid,t);
//    }

    ImGuiIO& io = ImGui::GetIO();
    if (io.MouseReleased[ImGuiMouseButton_Left]) fw->do_group_or_ungroup(getId());
    else fw->try_group_or_ungroup(getId());
}

void GroupNodeGui::draw(NodeView * fw) {
    Vec4f c = fw->getColor(getId());
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

    ContextParam & node_param = m_params[fw->getContextId()];

    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));

    ed::BeginNode(getId());
    ImVec2 posc = ImGui::GetCursorPos();
    node_param.cursor_position = Vec2d(posc.x,posc.y);

    if (isExpanded())
        ImGui::Dummy(ImVec2(node_param.size[0],node_param.header_size[1]-20));

    drawHeader(fw);


    m_minimum_size = ImVec2(std::max(node_param.header_size[0],node_param.pin_size[0]),
                                     node_param.header_size[1]+node_param.pin_size[1]);

    if (! isExpanded()) drawPins(fw);

    if (node_param.size[0]<m_minimum_size[0]) node_param.size[0] = m_minimum_size[0];
    if (node_param.size[1]<m_minimum_size[1]) node_param.size[1] = m_minimum_size[1];

    ed::EndNode();
    ImGui::PopStyleVar();
    ed::PopStyleColor();

    if (isExpanded()) {
        draw_resize(fw);
        show_nodes(fw);
        fit_size_to_childs(fw);
    }

}

void GroupNodeGui::draw_resize(NodeView * fw) {
    ed::NodeId resize_id(&m_resize);
    if (ed::IsNodeSelected(resize_id)) {
        ed::SelectNode(getId(),true);
        ed::DeselectNode(resize_id);
    }

    const float RESIZE_PADDING = fw->p_resizePadding.getValue();

    ed::SetNodePosition(resize_id, ed::GetNodePosition(getId())+ ImVec2(-RESIZE_PADDING,-RESIZE_PADDING)*0.5);

    ed::PushStyleColor(ed::StyleColor_GroupBorder, ImColor(0, 255, 0, 0));
    ed::PushStyleColor(ed::StyleColor_GroupBg, ImColor(0, 0, 0, 0));
    ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 5);
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImColor(0, 0, 0, 100));
//    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0);
    ed::BeginNode(resize_id);

    auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNodeBuilder();
    builder.m_IsGroup = true;

    Vec2d size = getSize(fw->getContextId());

    double w = std::max((float) size[0]+RESIZE_PADDING,m_minimum_size.x);
    double h = std::max((float) size[1]+RESIZE_PADDING,m_minimum_size.y);

    ImVec2 size_resize(w ,h );

    ImVec2 posHeader = ImGui::GetCursorScreenPos();
    ImGui::Dummy(size_resize);
    builder.m_GroupBounds = ImRect(posHeader, posHeader + size_resize);
    builder.m_GroupBounds.Floor();

    ed::EndNode();
//	ImGui::PopStyleVar();
    ed::PopStyleColor();
    ed::PopStyleColor();
    ed::PopStyleVar();

//    m_size = m_node->d_size.getValue();
}

void GroupNodeGui::show_nodes(NodeView * fw) {
//    auto node = m_node.lock();

    auto node = m_node.lock();
    if (!node) return;
    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());

    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = BaseNodeGui::get_or_create(*it);
        if (gui==NULL) continue;

        if (fw->getContextId().empty()) gui->draw(fw);
        else if (gui->isInContext(fw->getContextId())) gui->draw(fw);
    }


}

ed::NodeId GroupNodeGui::can_group(const std::string & cid, ax::NodeEditor::NodeId id,  NodeView * fw) {
    if (! isInContext(cid)) return 0;
    if (getId() == id) return 0;

    ContextParam & node_param = m_params[cid];
    const Vec2d & g_pos = node_param.position;
    const Vec2d & g_size = node_param.size;
    const Vec2d & h_size = node_param.header_size;

    auto pos = ed::ScreenToCanvas(ImGui::GetMousePos());

    if (!isExpanded()) {
        if (pos[0]<g_pos[0]) return 0;
        if (pos[0]>g_pos[0]+h_size[0]) return 0;
        if (pos[1]<g_pos[1]) return 0;
        if (pos[1]>g_pos[1]+h_size[1]) return 0;

        return getId();
    } else {
        if (pos[0]<g_pos[0]) return 0;
        if (pos[0]>g_pos[0]+g_size[0]) return 0;
        if (pos[1]<g_pos[1]) return 0;
        if (pos[1]>g_pos[1]+g_size[1]) return 0;
    }

    //We can group ... now we search in the sub groups
//    for (auto it=core::Context::getRootContext()->getGroups().cbegin();it!=core::Context::getRootContext()->getGroups().cend();it++) {
//        auto group_gui = (*it)->internalData().get_or_create<BaseNodeGui,GroupNodeGui>(*it);
//        if (group_gui==NULL) continue;
//        if (group_gui.get() == this) continue;
//        if (group_gui->getGroupId() != getNodeId()) continue;

//        ed::NodeId internal_group = group_gui->can_group(cid, id, fw);
//        if (internal_group) return internal_group;

//    }

    auto grouped = core::Context::getRootContext()->getGroupedNodes(getNodeId());
    //We can group ... now we search in the sub groups
    for (auto it=grouped.cbegin();it!=grouped.cend();it++) {
        auto group = std::dynamic_pointer_cast<core::GroupNode>(*it);
        if (!group) continue;

        auto group_gui = (*it)->internalData().get<BaseNodeGui,GroupNodeGui>();
        if (group_gui==NULL) continue;
        if (group_gui.get() == this) continue;

        ed::NodeId internal_group = group_gui->can_group(cid, id, fw);
        if (internal_group) return internal_group;
    }


    return getId();
}

//Pin IN
void GroupNodeGui::drawPinsIn(NodeView * fw, std::set<GuiPinData*> & rendered_pins) {
    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(getNodeId());

    const std::vector<LinkGui* > & links = fw->getLinks();
    for (unsigned i=0;i<links.size();i++) {
        auto l = links[i];
        auto pin_in = l->getPinIn();
        auto pin_out = l->getPinOut();
        if (pin_in==NULL) continue;
        if (pin_out==NULL) continue;

        if (rendered_pins.find(pin_in.get()) != rendered_pins.cend()) continue;
        if (pin_in->getOwnerNode()==NULL) continue;
        if (pin_out->getOwnerNode()==NULL) continue;

        auto node_in = pin_in->getOwnerNode()->getNode().lock();
        auto node_out = pin_out->getOwnerNode()->getNode().lock();

        if (node_in->getGroupId() != getNodeId()) continue;
        if (node_in->getGroupId() == node_out->getGroupId()) continue;
        if (model_grouped_nodes.find(node_in) != model_grouped_nodes.cend()) {
            pin_in->draw(fw);
            rendered_pins.insert(pin_in.get());
        }
    }

    for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
        GroupNodeGui::SPtr group_gui = (*it)->internalData().get<BaseNodeGui,GroupNodeGui>();
        if (group_gui==NULL) continue;
        if (group_gui.get() == this) continue;

        group_gui->drawPinsIn(fw,rendered_pins);
    }
}

//Pin Out
void GroupNodeGui::drawPinsOut(NodeView * fw, std::set<GuiPinData*> & rendered_pins) {
    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(getNodeId());

    const std::vector<LinkGui* > & links = fw->getLinks();
    for (unsigned i=0;i<links.size();i++) {
        auto l = links[i];
        auto pin_in = l->getPinIn();
        auto pin_out = l->getPinOut();
        if (pin_in==NULL) continue;
        if (pin_out==NULL) continue;

        if (rendered_pins.find(pin_out.get()) != rendered_pins.cend()) continue;
        if (pin_in->getOwnerNode()==NULL) continue;
        if (pin_out->getOwnerNode()==NULL) continue;

        auto node_in = pin_in->getOwnerNode()->getNode().lock();
        auto node_out = pin_out->getOwnerNode()->getNode().lock();

        if (node_out->getGroupId() != getNodeId()) continue;
        if (node_in->getGroupId() == node_out->getGroupId()) continue;
        if (model_grouped_nodes.find(node_out) != model_grouped_nodes.cend()) {
            pin_out->draw(fw);
            rendered_pins.insert(pin_out.get());
        }
    }

    for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
        GroupNodeGui::SPtr group_gui = (*it)->internalData().get<BaseNodeGui,GroupNodeGui>();
        if (group_gui==NULL) continue;
        if (group_gui.get() == this) continue;

        group_gui->drawPinsOut(fw,rendered_pins);
    }
}

void GroupNodeGui::drawPins(NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;

    ContextParam & node_param = m_params[fw->getContextId()];

    std::set<GuiPinData*> rendered;

    //Pin IN
    drawPinsIn(fw,rendered);

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0] + node_param.header_size[0],
                               node_param.cursor_position[1] + node_param.header_size[1]));

    //Pin Out
    drawPinsOut(fw,rendered);
}


//void GroupNodeGui::getLinks(std::vector<LinkGui*> & c) {
//    auto node = m_node.lock();
//    if (!node) return;

//    for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
//        core::BaseParameter::SPtr param = *it;
//        ParamInPin::SPtr pin_in = param->internalData().get_or_create<ParamInPin,ParamInPin>(param,this);
//        pin_in->getLinks(c);

//        ParamOutPin::SPtr pin_out = param->internalData().get_or_create<ParamOutPin,ParamOutPin>(param,this);
//        pin_out->getLinks(c);
//    }
//}


void GroupNodeGui::getLinks(std::vector<LinkGui*> & c) {
    auto node = m_node.lock();
    if (!node) return;
    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto n = *it;
        if (n->getGroupId() == getGroupId()) {
            auto node_gui = n->internalData().get<BaseNodeGui>();
            if (node_gui) node_gui->getLinks(c);
        }
    }
}

void GroupNodeGui::drawHeader(NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;

////    auto size = ed::GetNodeSize(getId());

    ContextParam & node_param = m_params[fw->getContextId()];
    std::string taskType = std::string("Group");

    double name_size = ImGui::CalcTextSize(node->getName().c_str()).x;
    double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;


    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                               node_param.cursor_position[1]));

    ImGui::TextUnformatted(node->getName().c_str());

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                               node_param.cursor_position[1]+15));
    ImGui::TextUnformatted(taskType.c_str());

    double sx = std::max(name_size,class_template_size);

    if (!isExpanded()) {
        ImGui::Spacing();
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(sx, 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    float pos_y_inout = ImGui::GetCursorPosY();

    float sz_in;
    for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
        core::BaseParameter::SPtr param = *it;

        if (param->internalData().has<ParamExportIn>()) {
            ParamInPin::SPtr data_link = param->internalData().get_or_create<ParamInPin, ParamInPin>(param,this);
            float calc = data_link->draw(fw, node_param.size[0]);
            sz_in = std::max(sz_in, calc);
        }
    }

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y_inout));

    float sz_out;
    for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
        core::BaseParameter::SPtr param = *it;

        if (param->internalData().has<ParamExportOut>()) {
            ParamOutPin::SPtr data_link = param->internalData().get_or_create<ParamOutPin, ParamOutPin>(param,this);
            float calc = data_link->draw(fw, node_param.size[0]);
            sz_out = std::max(sz_out, calc);
        }
    }

    node_param.header_size = Vec2d(sx,
                                   std::max(ImGui::GetCursorPos().y,pos_y_inout) - node_param.cursor_position[1]+20);
}

class GroupMenu : public ActionMenuNodeDrawer {
public:

    bool accept(core::BaseNode::SPtr n) override { return std::dynamic_pointer_cast<core::GroupNode>(n) != NULL; }

    BaseWidget::SPtr draw_tree(core::BaseNode::SPtr node) override {
        auto gui = node->internalData().get<BaseNodeGui>();
        if (!gui) return NULL;

        GroupNodeGui::SPtr node_gui = std::dynamic_pointer_cast<GroupNodeGui>(gui);
        if (!node_gui) return NULL;

        if (node_gui->isExpanded()) {
            if (ImGui::MenuItem("Group")) {
                node_gui->group();
            }
        } else {
            if (ImGui::MenuItem("Expand")) {
                node_gui->expand();
            }
        }

        return NULL;
    }

};

int menu_node = ActionMenuFactory::ActionMenuCreator()
.add_menu_node<GroupMenu>()
;

}
