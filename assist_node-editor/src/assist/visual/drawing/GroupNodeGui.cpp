#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/WidgetNodeConfig.h>

namespace assist::visual {

void GroupNodeGui::menuAction(NodeView * /*fw*/) {
    // if (ImGui::BeginPopup("Node Menu")) {
    //     ImGui::Text("%s",m_node.lock()->getName().c_str());
    //     ImGui::Separator();

    //     ActionMenuFactory::draw_as_tree(m_node);

    //     ImGui::EndPopup();
    // }
}

void GroupNodeGui::update_links() {
    // auto node = m_node.lock();
    // if (!node) return;

    // for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
    //     core::BaseParameter::SPtr param = *it;
    //     ParamInPin::SPtr pin_in = param->internalData().get_or_create<ParamInPin,ParamInPin>(param,this);
    //     pin_in->update_links();

    //     ParamOutPin::SPtr pin_out = param->internalData().get_or_create<ParamOutPin,ParamOutPin>(param,this);
    //     pin_out->update_links();
    // }
}

void GroupNodeGui::doubleClickAction(NodeView * /*fw*/) {
// //    if (isExpanded()) group();
// //    else expand();
//     auto backend = core::Context::getRootContext()->internalData().get_or_create<visual::Backend>();
//     BaseWidget::SPtr widget(new WidgetNodeConfig(getNode()));
//     backend->getActiveWindow()->addPopupWidget(widget,getNode().lock()->getName());
}

void GroupNodeGui::resizeAction(NodeView * /*fw*/) {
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
}

void GroupNodeGui::fit_size_to_childs(NodeView * fw) {
#ifdef NOGROUP
    ContextParam & node_param = m_params[fw->getContextId()];
    Vec2d g_pos = node_param.position;
    Vec2d max_pos = node_param.position;

    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = NodeGuiFactory::create(*it);
        if (gui==NULL) continue;

        auto pos = gui->getPosition(fw->getContextId());
        auto sz = gui->getSize(fw->getContextId());

        if (g_pos[0]>pos[0]-10) g_pos[0] = pos[0]-10;
        if (g_pos[1]>pos[1]-node_param.header_size[1]) g_pos[1] = pos[1] - node_param.header_size[1];
        if (max_pos[0] < pos[0]+sz[0]+40) max_pos[0] = pos[0]+sz[0]+40;
        if (max_pos[1] < pos[1]+sz[1]+30) max_pos[1] = pos[1]+sz[1]+30;
    }

    node_param.position = g_pos;
    node_param.size = max_pos - g_pos;
//    if (maxsz[0]>node_param.size[0]) node_param.size[0] = maxsz[0];
//    if (maxsz[1]>node_param.size[1]-node_param.header_size[1]) node_param.size[1] = maxsz[1]+node_param.header_size[1]+30;
#endif
}

void GroupNodeGui::translate(const std::string & cid,const Vec2d & t) {
#ifdef NOGROUP
    auto node = m_node.lock();
    if (!node) return;

    auto & params = m_params[cid];
    params.position += t;

    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());
    for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
        auto gui = NodeGuiFactory::create(*it);
        if (gui==NULL) continue;

        Vec2d translation = t;

//        Vec2d pos = gui->getPosition(cid);
//        if (pos[0]+t[0]<params.position[0]+10) translation[0] = 0;
//        if (pos[1]+t[1]<params.position[1]+params.header_size[1]+10) translation[1] = 0;

        gui->translate(cid,translation);
    }
#endif
}

void GroupNodeGui::dragAction(NodeView * fw) {
#ifdef NOGROUP
    auto prev_pos = getPosition(fw->getContextId());
    auto pos = ed::GetNodePosition(getId());

    translate(fw->getContextId(), Vec2d(pos.x,pos.y) - prev_pos);

    ImGuiIO& io = ImGui::GetIO();
    if (io.MouseReleased[ImGuiMouseButton_Left]) fw->do_group_or_ungroup(getId());
    else fw->try_group_or_ungroup(getId());
#endif
}

void GroupNodeGui::draw(NodeView * fw) {
#ifdef NOGROUP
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

    m_minimum_size = Vec2d(std::max(node_param.header_size[0],node_param.pin_size[0]),
                                    node_param.header_size[1]+node_param.pin_size[1]);

    if (! isExpanded())
        drawPins(fw);

    if (node_param.size[0]<m_minimum_size[0]) node_param.size[0] = m_minimum_size[0];
    if (node_param.size[1]<m_minimum_size[1]) node_param.size[1] = m_minimum_size[1];

//    if (isExpanded())

    ed::EndNode();
    ImGui::PopStyleVar();
    ed::PopStyleColor();

    if (isExpanded()) {
        draw_resize(fw);

        show_nodes(fw);
        if (! ImGui::IsKeyDown(ImGuiKey_LeftCtrl))
            fit_size_to_childs(fw);
    }
#endif
}

void GroupNodeGui::draw_resize(NodeView * fw) {
#ifdef NOGROUP
    Vec2d size = getSize(fw->getContextId());

    ContextParam & node_param = m_params[fw->getContextId()];

    auto pos = getPosition(fw->getContextId());
    ImVec2 posHeader(pos[0],pos[1] + node_param.header_size[1] - 5);
    double w = (float) size[0] + 15;
    double h = (float) size[1] - node_param.header_size[1] + 5;
    ImVec2 size_resize(w ,h );

    auto drawList  = ImGui::GetWindowDrawList();

    auto& editorStyle = ed::GetStyle();
    drawList->AddRectFilled(posHeader,posHeader + size_resize,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
    drawList->AddRect(posHeader,posHeader + size_resize,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,5);
#endif
}

void GroupNodeGui::show_nodes(NodeView * fw) {
#ifdef NOGROUP
//    auto node = m_node.lock();

    auto node = m_node.lock();
    if (!node) return;
    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());

    ContextParam & node_param = m_params[fw->getContextId()];
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = NodeGuiFactory::create(*it);
        if (gui==NULL) continue;

        if (!gui->hasParam(fw->getContextId())) {
            //Automatic created nodes !
            gui->setPosition(fw->getContextId(),Vec2d(node_param.position[0]+10,
                                                      node_param.position[1]+node_param.header_size[1]+10));

        }

        if (fw->getContextId().empty() || gui->isInContext(fw->getContextId())) {
            auto pos = gui->getPosition(fw->getContextId());
            if (pos[0] < node_param.position[0]) gui->setPositionX(fw->getContextId(),node_param.position[0]+10);
            if (pos[1] < node_param.position[1] + node_param.header_size[1]) gui->setPositionY(fw->getContextId(),node_param.position[1] + node_param.header_size[1]);

            ed::PushStyleColor(ed::StyleColor_NodeBorder, ImVec4(0,255,0,255));
            gui->draw(fw);
            ed::PopStyleColor();
            ed::SetNodeZPosition(gui->getId(),25555);
        }
    }
#endif

}

ed::NodeId GroupNodeGui::can_group(const std::string & cid, ax::NodeEditor::NodeId id,  NodeView * fw) {
#ifdef NOGROUP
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

#endif
    return getId();
}

//Pin IN
void GroupNodeGui::find_pins(NodeView * fw, std::set<GuiPinData*> & rendered, const std::set<core::BaseNode::SPtr> & in_nodes) {
//    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(getNodeId());

#ifdef DISABLE8DURING_NOGROUP

    const std::vector<LinkGui* > & links = fw->getLinks();
    for (unsigned i=0;i<links.size();i++) {
        auto l = links[i];
        auto pin_in = l->getPinIn();
        auto pin_out = l->getPinOut();
        if (pin_in==NULL) continue;
        if (pin_out==NULL) continue;

        if (pin_in->getOwnerNode()==NULL) continue;
        if (pin_out->getOwnerNode()==NULL) continue;

        auto node_in = pin_in->getOwnerNode()->getNode().lock();
        auto node_out = pin_out->getOwnerNode()->getNode().lock();

        bool in_out = in_nodes.find(node_in) == in_nodes.cend() &&
                      in_nodes.find(node_out) != in_nodes.cend();

        bool out_in = in_nodes.find(node_in) != in_nodes.cend() &&
                      in_nodes.find(node_out) == in_nodes.cend();

        if (out_in) rendered.insert(pin_in.get());
        if (in_out) rendered.insert(pin_out.get());
    }
#endif
}


void GroupNodeGui::get_internal_nodes(size_t  nodeid, std::set<core::BaseNode::SPtr> & nodes) {
#ifdef NOGROUP
    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(nodeid);

    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        nodes.insert((*it));

        if (std::dynamic_pointer_cast<core::GroupNode>(*it)) {
            get_internal_nodes((*it)->getId(), nodes);
        }
    }
#endif
}

void GroupNodeGui::drawPins(NodeView * fw) {
#ifdef NOGROUP
    auto node = m_node.lock();
    if (!node) return;

    ContextParam & node_param = m_params[fw->getContextId()];

    std::set<core::BaseNode::SPtr> internal_nodes;
    get_internal_nodes(getNodeId(), internal_nodes);

    std::set<GuiPinData*> rendered;
    find_pins(fw,rendered,internal_nodes);

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                               node_param.cursor_position[1] + node_param.header_size[1]));

    //Pin IN
    for (auto it=rendered.cbegin();it!=rendered.cend();it++) {
        if ((*it)->type()) (*it)->draw(fw);
    }
    double sx = ImGui::GetCursorPosY()-node_param.cursor_position[1];

    ImGui::SetCursorPosY(node_param.cursor_position[1] + node_param.header_size[1]);

    //Pin Out
    for (auto it=rendered.cbegin();it!=rendered.cend();it++) {
        ImGui::SetCursorPosX(node_param.cursor_position[0] + node_param.header_size[0]-20);

        if (! (*it)->type()) (*it)->draw(fw);
    }
    double sy = ImGui::GetCursorPosY()-node_param.cursor_position[1];

    node_param.header_size[1] = std::max(std::max(sx,sy),m_minimum_size[1]);
//    if (node_param.size[1]<m_minimum_size[1]) node_param.size[1]=m_minimum_size[1];
#endif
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
#ifdef NOGROUP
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
#endif
}

void GroupNodeGui::drawHeader(NodeView * fw) {
#ifdef NOGROUP
    auto node = m_node.lock();
    if (!node) return;

////    auto size = ed::GetNodeSize(getId());

    ContextParam & node_param = m_params[fw->getContextId()];
    std::string taskType = std::string("Group");

    double name_size = ImGui::CalcTextSize(node->getName().c_str()).x;
    double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;


    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                               node_param.cursor_position[1]));

//    ImGui::PushItemWidth(ImGui::CalcTextSize(node->getName().c_str()).x);
//    if (ImGui::TreeNodeEx(node->getName().c_str())) {
//        expand();
//        ImGui::TreePop();
//    } else {
//        group();
//    }
//    ImGui::PopItemWidth();

    ImGui::PushID(&p_expanded);
    if (isExpanded()) {
        if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Down)) group();
    } else {
        if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right)) expand();
    }
    ImGui::PopID();

    ImGui::SameLine();

    ImGui::TextUnformatted(node->getName().c_str());

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                               node_param.cursor_position[1]+15));
    ImGui::TextUnformatted(taskType.c_str());

    float sx = std::max(name_size,class_template_size);

    if (!isExpanded()) {
        ImGui::Spacing();
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(sx, 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    float pos_y_inout = ImGui::GetCursorPosY();

    float sz_in = 0.0;
    for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
        core::BaseParameter::SPtr param = *it;

        ParamInPin::SPtr data_link = param->internalData().get_or_create<ParamInPin, ParamInPin>(param,this);
        float calc = data_link->draw(fw, node_param.size[0]);
        sz_in = std::max(sz_in, calc);
    }

    float s_in = ImGui::GetCursorPos().y;
    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y_inout));

    float sz_out = 0.0;
    for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
        core::BaseParameter::SPtr param = *it;

        ParamOutPin::SPtr data_link = param->internalData().get_or_create<ParamOutPin, ParamOutPin>(param,this);
        float calc = data_link->draw(fw, getSize(fw->getContextId())[0]);
        sz_out = std::max(sz_out, calc);
    }

    float s_out = ImGui::GetCursorPos().y;
    float size_pins = std::max(s_in,s_out);

    node_param.header_size = Vec2d(std::max(sx,sz_in + sz_out + 20),
                                   size_pins - node_param.cursor_position[1]+20);

#endif
}
#ifdef NOGROUP
class GroupMenu : public ActionMenuNodeDrawer {
public:

    bool accept(core::BaseNode::SPtr n) override { return std::dynamic_pointer_cast<core::GroupNode>(n) != NULL; }

    void draw_tree(core::BaseNode::SPtr node) override {
        auto gui = node->internalData().get<BaseNodeGui>();
        if (!gui) return;

        GroupNodeGui::SPtr node_gui = std::dynamic_pointer_cast<GroupNodeGui>(gui);
        if (!node_gui) return;

        if (node_gui->isExpanded()) {
            if (ImGui::MenuItem("Group")) {
                node_gui->group();
            }
        } else {
            if (ImGui::MenuItem("Expand")) {
                node_gui->expand();
            }
        }
    }

};

int menu_node = ActionMenuFactory::ActionMenuCreator()
.add_menu_node<GroupMenu>()
;
#endif
}
