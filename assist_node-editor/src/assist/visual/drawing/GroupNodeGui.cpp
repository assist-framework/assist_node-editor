#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>

#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/BlockNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/GeneralNodeGui.h>

namespace assist::visual {

GroupNodeGui::GroupNodeGui()
    : p_name(_init(std::string("group"),"name",""))
    , p_expanded(_init(false,"expanded",""))
    , m_group_id((size_t) this)
    , m_ID(this)
{
    m_groups_pin = std::shared_ptr<GroupNodePinGui>(new GroupNodePinGui());
}

GroupNodeGui::~GroupNodeGui() {
    auto model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;
        gui->setGroup(0);
    }
}

void GroupNodeGui::drawTreeMenu(NodeView * ) {
    if (ImGui::TreeNodeEx(getName(),ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TreePop();
    }
}

void GroupNodeGui::showInsight(std::chrono::system_clock::time_point & , void *& ) {

}


void GroupNodeGui::deleteNode() {
    NodeEditor::getContext()->deleteGroup(this);
}


void GroupNodeGui::menuAction(NodeView * /*fw*/) {
    // if (ImGui::BeginPopup("Node Menu")) {
    //     ImGui::Text("%s",m_node.lock()->getName().c_str());
    //     ImGui::Separator();

    //     ActionMenuFactory::draw_as_tree(m_node);

    //     ImGui::EndPopup();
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
    ContextParam & node_param = m_params[fw->getContextId()];
    Vec2d g_pos = node_param.position;
    Vec2d max_pos = node_param.position;

    // node_param.size = m_header_size;

    float border_left = ed::GetNodeSize(m_input.getId()).x;
    float border_right = ed::GetNodeSize(m_output.getId()).x;

    auto model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;

        auto pos = gui->getPosition(fw->getContextId());
        auto sz = gui->getSize(fw->getContextId());

        if (g_pos[0]>pos[0]-border_left) g_pos[0] = pos[0]-border_left;
        if (g_pos[1]>pos[1]-m_header_size[1]-15) g_pos[1] = pos[1] - m_header_size[1] -15;
        if (max_pos[0] < pos[0]+sz[0]+border_right) max_pos[0] = pos[0]+sz[0]+border_right;
        if (max_pos[1] < pos[1]+sz[1]+15) max_pos[1] = pos[1]+sz[1]+15;
    }

    node_param.position = g_pos;
    if (isExpanded()) node_param.size = max_pos - g_pos;
    // node_param.size[0] += 40;

    if (node_param.size[0] < m_header_size[0]) node_param.size[0] = m_header_size[0];
    if (node_param.size[1] < m_header_size[1]) node_param.size[1] = m_header_size[1];
}

void GroupNodeGui::translate(const std::string & cid,const Vec2d & t) {
    auto & params = m_params[cid];
    params.position += t;

    auto model_grouped_nodes = getChilds();
    for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
        auto gui = *it;
        gui->translate(cid,t);
    }

}

void GroupNodeGui::dragAction(NodeView * fw) {
    auto prev_pos = getPosition(fw->getContextId());
    auto pos = ed::GetNodePosition(getId());

    translate(fw->getContextId(), Vec2d(pos.x,pos.y) - prev_pos);
}

Vec4f GroupNodeGui::getColor(NodeView * fw) {
    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) return it->second;
    }

    return fw->get_group_color();
}

void GroupNodeGui::draw(NodeView * fw) {
//    m_childs.clear();
//    const auto & nodes = core::Context::getRootContext()->getNodes();
//    for (auto it=nodes.cbegin();it!=nodes.cend();it++) {
//        auto n = NodeEditor::toGui(*it);
//        if (n == NULL) continue;
//        if (n->getGroup() == getGroupId()) {
//            m_childs.insert(n.get());
//        }
//    }

    Vec4f c = (fw->getGroupingGroup() == this) ? Vec4f(0, 1.0, 0, 0.9) : getColor(fw);
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],0));
    // ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

    ContextParam & node_param = m_params[fw->getContextId()];

    ed::BeginNode(getId());

    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));

    ImVec2 posc = ImGui::GetCursorPos();

    m_header_size[0] = drawHeader(node_param.size[0]) + 30 + size_padding_x();
    m_header_size[1] = ImGui::GetCursorPosY() - posc.y + size_padding_y();

    if (!isExpanded()) {
        float space = 40;

        float sz_in = m_groups_pin->calc_input_size() + space;
        float sz_out = m_groups_pin->calc_output_size();
        m_header_size[0] = std::max(m_header_size[0],sz_in + sz_out + size_padding_x());

        auto py = ImGui::GetCursorPosY();
        m_groups_pin->draw_input(fw);

        ImGui::SetCursorPosX(ImGui::GetCursorPosX()+sz_in);
        ImGui::SetCursorPosY(py);
        m_groups_pin->draw_output(fw,sz_out);

        node_param.size[0] = m_header_size[0];
        node_param.size[1] = ed::GetNodeSize(getId()).y;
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

    if (isExpanded()) {
        auto sz_y = node_param.size[1]-m_header_size[1] - size_padding_y();

        // float sz_in = m_groups_pin->calc_input_size() + space;

        ed::BeginNode(m_input.getId());
            ed::SetNodePosition(m_input.getId(), ImVec2(node_param.position[0],node_param.position[1]+m_header_size[1]));
            // auto p1 = ImGui::GetCursorPos();
            // ImGui::Dummy(ImVec2(0,sz_y));
            // ImGui::SetCursorPos(p1);
            m_groups_pin->draw_input_redirect(fw,sz_y,ed::IsNodeSelected(m_input.getId()));
        ed::EndNode();

        auto sz_output = ed::GetNodeSize(m_output.getId());
        ed::BeginNode(m_output.getId());
            ed::SetNodePosition(m_output.getId(), ImVec2(node_param.position[0]+node_param.size[0]-sz_output.x,node_param.position[1]+m_header_size[1]));
            // auto p2 = ImGui::GetCursorPos();
            // ImGui::Dummy(ImVec2(0,sz_y));
            // ImGui::SetCursorPos(p2);

            float sz_out = m_groups_pin->calc_output_size();
            m_groups_pin->draw_output_redirect(fw,sz_out,sz_y,ed::IsNodeSelected(m_output.getId()));
        ed::EndNode();

        m_groups_pin->draw_redirect();
    }

    // ImGui::PopStyleVar();
    ed::PopStyleColor();

    if (isExpanded()) {
        show_nodes(fw);
    }

//
//        m_minimum_size = m_header_size;
}


GroupNodeGui * GroupNodeGui::can_group(const std::string & cid, ax::NodeEditor::NodeId id,  NodeView * fw) {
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
        if (GroupNodeGui * g = dynamic_cast<GroupNodeGui*>(*it)) {
            auto res = g->can_group(cid,id,fw);
            if (res) return res;
        }
    }

    return this;
}


std::set<BaseNodeGui *> GroupNodeGui::getChilds() const {
    std::set<BaseNodeGui *> res;

    for (auto it=NodeEditor::getContext()->getGroups().cbegin();it!=NodeEditor::getContext()->getGroups().cend();it++) {
        auto gui = (*it);
        if (gui==NULL) continue;

        if (gui->getGroup()==getGroupId())
            res.insert(gui.get());
    }

    const auto & nodes = core::Context::getRootContext()->getNodes();
    for (auto it=nodes.cbegin();it!=nodes.cend();it++) {
        auto gui = NodeEditor::toGui((*it).get());
        if (gui==NULL) continue;
        gui->fillGrouped(getGroupId(),res);
            // getGroup()==getGroupId())
            // res.insert(gui.get());
    }

    // // return res;
    // std::vector<ed::NodeId> nodes;
    // nodes.resize(ed::GetNodeCount());
    // unsigned n = ed::GetOrderedNodeIds(nodes.data(),nodes.size());

    // std::cout << "N nodes = " << n << std::endl;
    // for (unsigned i=0;i<nodes.size();i++) {
    //     auto action = nodes[i].AsPointer<NodeActionGui>();
    //     if (auto bgui = dynamic_cast<BaseNodeGui*>(action)) {
    //         if (bgui->p_group.getValue() == getGroupId()) {
    //             res.insert(bgui);
    //         }
    //     }
    // }

    return res;
}

void GroupNodeGui::setGroup(NodeView * fw, const std::set<BaseNodeGui*> & selectedNodes) {
    for (auto it = selectedNodes.cbegin();it!=selectedNodes.cend();it++) {
        BaseNodeGui* gui = (*it);
        
        auto current_group = NodeEditor::getContext()->getGroup(gui);
        if (current_group) current_group->ungroup(fw,gui);

        gui->setGroup(getGroupId());
    }
    fit_size_to_childs(fw);
}

void GroupNodeGui::show_nodes(NodeView * fw) {
    ContextParam & node_param = m_params[fw->getContextId()];
    auto model_grouped_nodes = getChilds();
    auto z_group = ed::GetNodeZPosition(getId());

    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;

        if (!gui->hasParam(fw->getContextId())) {
            //Automatic created nodes !
            gui->setPosition(fw->getContextId(),Vec2d(node_param.position[0]+10,
                                                      node_param.position[1]+m_header_size[1]+20));

        }

        if (fw->getContextId().empty() || gui->isInContext(fw->getContextId())) {
            ed::SetNodeZPosition(gui->getId(),z_group+1);
            gui->draw(fw);
        }
    }
}


void GroupNodeGui::update_links(std::vector<LinkGui*> & links) {
    m_groups_pin->getInternalSockets().clear();
    gather_sockets(m_groups_pin->getInternalSockets());
    m_groups_pin->sync_external_pins(links);

    if (isExpanded())
        m_groups_pin->redirect_links(links);
}


void GroupNodeGui::get_links(std::vector<LinkGui*> & /*links*/) {
    // auto model_grouped_nodes = getChilds();

    // if(isExpanded()) {
    //     // for (BaseNodeGui* gui : model_grouped_nodes)
    //         // gui->get_links(links);
    // } else {
    //     for (BaseNodeGui* gui : model_grouped_nodes)
    //         gui->get_links(links);
    // }
}

float GroupNodeGui::drawHeader(float size) {
    double name_size = ImGui::CalcTextSize(p_name.getValue().c_str()).x;

    double posx = ImGui::GetCursorPosX();
    ImGui::PushID(&p_expanded);
    if (isExpanded()) {
        if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Down)) group();
    } else {
        if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right)) expand();
    }
    ImGui::PopID();

    ImGui::SameLine();

    ImGui::SetCursorPosX(posx + (size - name_size) * 0.5);
    ImGui::TextUnformatted(p_name.getValue().c_str());

    return name_size;
}

void GroupNodeGui::reset_visibility() {
    auto model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;
        gui->reset_visibility();
    }
}

void GroupNodeGui::gather_sockets(std::vector<BaseSocket*> & sockets) const {
    auto model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;
        gui->gather_sockets(sockets);
    }
}

}
