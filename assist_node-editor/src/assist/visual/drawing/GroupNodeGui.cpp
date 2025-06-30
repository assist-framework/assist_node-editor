#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>

namespace assist::visual {

void GroupNodeGui::drawTreeMenu(NodeView * fw) {
    if (ImGui::TreeNodeEx(getName(),ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TreePop();
    }
}

void GroupNodeGui::showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) {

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
    if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) return;

    ContextParam & node_param = m_params[fw->getContextId()];
    Vec2d g_pos = node_param.position;
    Vec2d max_pos = node_param.position;

    auto & model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = (*it);

        auto pos = gui->getPosition(fw->getContextId());
        auto sz = gui->getSize(fw->getContextId());

        if (g_pos[0]>pos[0]-10) g_pos[0] = pos[0]-10;
        if (g_pos[1]>pos[1]-m_header_size[1]) g_pos[1] = pos[1] - m_header_size[1];
        if (max_pos[0] < pos[0]+sz[0]+20) max_pos[0] = pos[0]+sz[0]+20;
        if (max_pos[1] < pos[1]+sz[1]+20) max_pos[1] = pos[1]+sz[1]+20;
    }

    node_param.position = g_pos;
    node_param.size = max_pos - g_pos;
//    m_header_size = node_param.size;
//    if (maxsz[0]>node_param.size[0]) node_param.size[0] = maxsz[0];
//    if (maxsz[1]>node_param.size[1]-node_param.header_size[1]) node_param.size[1] = maxsz[1]+node_param.header_size[1]+30;
}

void GroupNodeGui::translate(const std::string & cid,const Vec2d & t) {
    auto & params = m_params[cid];
    params.position += t;

    auto & model_grouped_nodes = getChilds();
    for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
        auto gui = (*it);

        Vec2d translation = t;

//        Vec2d pos = gui->getPosition(cid);
//        if (pos[0]+t[0]<params.position[0]+10) translation[0] = 0;
//        if (pos[1]+t[1]<params.position[1]+params.header_size[1]+10) translation[1] = 0;

        gui->translate(cid,translation);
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
    m_childs.clear();
    const auto & nodes = core::Context::getRootContext()->getNodes();
    for (auto it=nodes.cbegin();it!=nodes.cend();it++) {
        auto n = NodeEditor::toGui(*it);
        if (n == NULL) continue;
        if (n->getGroup() == getGroupId()) {
            m_childs.insert(n.get());
        }
    }

    Vec4f c = (fw->getGroupingGroup() == this) ? Vec4f(0, 1.0, 0, 0.9) : getColor(fw);
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

    ContextParam & node_param = m_params[fw->getContextId()];

    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));

    ed::BeginNode(getId());
    ImVec2 posc = ImGui::GetCursorPos();

    m_header_size[0] = drawHeader(node_param.size[0]);
    m_header_size[1] = ImGui::GetCursorPosY() - posc.y;

    if (! isExpanded()) {
        drawPins(fw,node_param.size[0]);


    } else {
        fit_size_to_childs(fw);
    }

    ImGui::Dummy(ImVec2(node_param.size[0],node_param.size[1]));

    ed::EndNode();

    ImGui::PopStyleVar();
    ed::PopStyleColor();

    if (isExpanded()) {
        show_nodes(fw);
    }

//
//        m_minimum_size = m_header_size;
}

// void GroupNodeGui::draw_resize(NodeView * fw) {
// #ifdef NOGROUP
//     Vec2d size = getSize(fw->getContextId());

//     ContextParam & node_param = m_params[fw->getContextId()];

//     auto pos = getPosition(fw->getContextId());
//     ImVec2 posHeader(pos[0],pos[1] + node_param.header_size[1] - 5);
//     double w = (float) size[0] + 15;
//     double h = (float) size[1] - node_param.header_size[1] + 5;
//     ImVec2 size_resize(w ,h );

//     auto drawList  = ImGui::GetWindowDrawList();

//     auto& editorStyle = ed::GetStyle();
//     drawList->AddRectFilled(posHeader,posHeader + size_resize,ImColor(20, 20, 20, 80),editorStyle.NodeRounding,0);
//     drawList->AddRect(posHeader,posHeader + size_resize,ImColor(200, 200, 200, 200),editorStyle.NodeRounding,0,5);
// #endif
// }

void GroupNodeGui::show_nodes(NodeView * fw) {
    ContextParam & node_param = m_params[fw->getContextId()];
    auto & model_grouped_nodes = getChilds();

    Vec2d sz(0,0);
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = (*it);

        if (!gui->hasParam(fw->getContextId())) {
            //Automatic created nodes !
            gui->setPosition(fw->getContextId(),Vec2d(node_param.position[0]+10,
                                                      node_param.position[1]+m_header_size[1]+20));

        }

        if (fw->getContextId().empty() || gui->isInContext(fw->getContextId())) {
            auto pos = gui->getPosition(fw->getContextId());
            if (pos[0] < node_param.position[0]) gui->setPositionX(fw->getContextId(),node_param.position[0]+10);
            if (pos[1] < node_param.position[1] + m_header_size[1] + 20) gui->setPositionY(fw->getContextId(),node_param.position[1] + m_header_size[1] + 20);

            ed::PushStyleColor(ed::StyleColor_NodeBorder, ImVec4(0,255,0,255));
            gui->draw(fw);
            ed::PopStyleColor();
            ed::SetNodeZPosition(gui->getId(),25555);

            auto np = ed::GetNodePosition(gui->getId());
            auto ns = ed::GetNodeSize(gui->getId());
            sz[0] = std::max(np.x+ns.x-node_param.position[0],sz[0]);
            sz[1] = std::max(np.y+ns.y-node_param.position[1],sz[1]);
        }
    }

    node_param.size = sz;
}



//Pin IN
void GroupNodeGui::find_pins(NodeView * fw, std::set<GuiPinData*>  & rendered_in, std::set<GuiPinData*>  & rendered_out,const std::set<NodePinGui*> & pin_in_nodes) {
    const std::vector<LinkGui* > & links = fw->getLinks();

    for (unsigned i=0;i<links.size();i++) {
        auto l = links[i];

        auto pin_in = l->getPinIn().lock();
        if (pin_in==NULL) continue;
        auto pin_out = l->getPinOut().lock();
        if (pin_out==NULL) continue;

        bool found_in = pin_in_nodes.find(pin_in.get()) != pin_in_nodes.cend();
        bool found_out = pin_in_nodes.find(pin_out.get()) != pin_in_nodes.cend();

        if (found_in && !found_out) rendered_in.insert(pin_in->getPinDataIn());
        if (!found_in && found_out) rendered_out.insert(pin_out->getPinDataOut());
    }
}

//inline void getPinsFromNode(std::set<NodePinGui *> &pins,core::BaseNode* node) {
//    if (auto connectable = dynamic_cast<core::BaseDataNode*>(node)) {
//        auto gui_pin = connectable->internalData().get<NodePinGui>();
//        if (gui_pin) pins.insert(gui_pin.get());
//    } else if (auto connectable_node = dynamic_cast<core::BaseLinkContainer*>(node)) {
//        for (auto c = connectable_node->getConnectableIterator();! c->end();c->next()) {
//            auto gui_pin = c->get()->internalData().get<NodePinGui>();
//            if (gui_pin) pins.insert(gui_pin.get());
//        }
//    }
//}



void GroupNodeGui::getPins(std::set<NodePinGui *> &pins) {
    for (auto it=getChilds().cbegin();it!=getChilds().cend();it++) {
        (*it)->getPins(pins);
    }
}

bool contains(const std::set<GuiPinData*> c,GuiPinData* p) {
    for (auto it=c.cbegin();it!=c.cend();it++) {
        if((*it) == p) return true;
    }
    return false;
}

void GroupNodeGui::drawPins(NodeView * fw, float sz) {
    std::set<NodePinGui*> internal_nodes;
    getPins(internal_nodes);

    std::set<GuiPinData*> rendered_in;
    std::set<GuiPinData*> rendered_out;
    find_pins(fw,rendered_in,rendered_out,internal_nodes);

    float sz_in=0;
    float sz_out=0;
    float childs_width = 0.0;

    auto & model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = (*it);

        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(sz, 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        ed::PinId pin_id(this);
        ed::BeginPin(pin_id, ed::PinKind::Input);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::RoundSquare;

        const int s_PinIconSize = 24;
        ImColor color(255,0,255,255);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, true, color, ImColor(32, 32, 32, 255));

        ed::EndPin();
        ImGui::SameLine();


        float w = gui->drawHeader(sz) + 40;
        childs_width = std::max(childs_width,w);

        std::set<NodePinGui *> pins;
        gui->getPins(pins);

        float py = ImGui::GetCursorPosY();

        for (auto it=pins.cbegin();it!=pins.cend();it++) {
            auto in = (*it)->getPinDataIn();
            if (! contains(rendered_in,in)) continue;
            sz_in=std::max(sz_in,(*it)->draw(fw,sz));
        }

        float sz_y_in = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(py);

        for (auto it=pins.cbegin();it!=pins.cend();it++) {
            auto out = (*it)->getPinDataOut();
            if (! contains(rendered_out,out)) continue;
             sz_out=std::max(sz_out,(*it)->draw(fw,sz));
        }

        float sz_y_out = ImGui::GetCursorPosY();

        ImGui::SetCursorPosY(std::max(sz_y_in,sz_y_out));
    }


    childs_width = std::max(childs_width,sz_in + sz_out);

    ContextParam & node_param = m_params[fw->getContextId()];
    node_param.size[0] = std::max(m_header_size[0],(double) childs_width);
    node_param.size[1] = 0;
}

void GroupNodeGui::getLinks(std::vector<LinkGui*> & c) {
    const auto & nodes = core::Context::getRootContext()->getNodes();
    for (auto it = nodes.cbegin();it != nodes.cend();it++) {
        auto n = NodeEditor::toGui(*it);
        if (n->getGroup() == getGroupId()) {
            n->getLinks(c);
        }
    }
}

float GroupNodeGui::drawHeader(float size) {
    std::string taskType = std::string("Group");

    double name_size = ImGui::CalcTextSize(p_name.getValue().c_str()).x;
    double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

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

    ImGui::SetCursorPosX(posx + (size - class_template_size) * 0.5);
    ImGui::TextUnformatted(taskType.c_str());

    // float sx = ed::GetNodeSize(getId()).x - 15;

    ImGui::Spacing();
    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(size, 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    return std::max(name_size,class_template_size);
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
