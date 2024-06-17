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

void GroupNodeGui::doubleClickAction(NodeView * fw) {
    if (isExpanded()) group();
    else {
        fit_size_to_childs(fw);
        expand();
    }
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

    fit_size_to_childs(fw);

    if (size[0] < m_minimum_size[0]) size[0] = m_minimum_size[0];
    if (size[1] < m_minimum_size[1]) size[1] = m_minimum_size[1];
}

void GroupNodeGui::fit_size_to_childs(NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;


    ContextParam & node_param = m_params[fw->getContextId()];
    const Vec2d & g_pos = node_param.position;

    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = BaseNodeGui::get_or_create(*it);
        if (gui==NULL) continue;

        auto pos = gui->getPosition(fw->getContextId());
        if (pos[0]<g_pos[0] || pos[1]<g_pos[1]) {
            if (pos[0]<g_pos[0]) pos[0] = g_pos[0];
            if (pos[1]<g_pos[1]) pos[1] = g_pos[1];
            gui->setPosition(fw->getContextId(),pos);
        }

        auto sz = gui->getSize(fw->getContextId());

        if (m_minimum_size[0] < (pos[0]+sz[0])-g_pos[0]) m_minimum_size[0] = (pos[0]+sz[0])-g_pos[0];
        if (m_minimum_size[1] < (pos[1]+sz[1])-g_pos[1]) m_minimum_size[1] = (pos[1]+sz[1])-g_pos[1];
    }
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
//    ed::PushStyleColor(ed::StyleColor_GroupBorder, ImColor(255, 0, 0, 0));
//    ed::PushStyleColor(ed::StyleColor_GroupBg, ImColor(0, 0, 0,0));
//    ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 1);
//    ed::PushStyleColor(ed::StyleColor_NodeBg, ImColor(0, 0, 0,0));
//    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0);

    Vec4f c = fw->getColor(getId());
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

    ContextParam & node_param = m_params[fw->getContextId()];

//    const Vec2d & size = node_param.size;

    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));

    ed::BeginNode(getId());
//    auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNodeBuilder();
//    builder.m_IsGroup = true;
    ImVec2 posc = ImGui::GetCursorPos();
    node_param.cursor_position = Vec2d(posc.x,posc.y);

    if (isExpanded())
        ImGui::Dummy(ImVec2(node_param.size[0],node_param.header_size[1]));

//    const float RESIZE_PADDING = fw->p_resizePadding.getValue();
//    double w = (float) size[0]+RESIZE_PADDING;
//    double h = (float) size[1]+RESIZE_PADDING;

//    ImVec2 size_resize(w ,h );


    drawHeader(fw);


    m_minimum_size = ImVec2(std::max(node_param.header_size[0],node_param.pin_size[0]),
                                     node_param.header_size[1]+node_param.pin_size[1]);

    if (! isExpanded()) drawPins(fw);

    if (node_param.size[0]<m_minimum_size[0]) node_param.size[0] = m_minimum_size[0];
    if (node_param.size[1]<m_minimum_size[1]) node_param.size[1] = m_minimum_size[1];

//    ed::Group(size_resize);
//    ImVec2 posHeader = ImGui::GetCursorScreenPos();
//    ImGui::Dummy(size_resize);
//    builder.m_GroupBounds = ImRect(posHeader, posHeader + size_resize);
//    builder.m_GroupBounds.Floor();

    ed::EndNode();
    ImGui::PopStyleVar();
//    ed::PopStyleColor();
    ed::PopStyleColor();
//    ed::PopStyleVar();

    if (isExpanded()) {
        draw_resize(fw);
        show_nodes(fw);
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
    ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 0);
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

//        std::cout << "DRAW_NODE: " << (*it)->getName() << std::endl;
        if (fw->getContextId().empty()) gui->draw(fw);
        else if (gui->isInContext(fw->getContextId())) gui->draw(fw);
    }


}

ed::NodeId GroupNodeGui::can_group(const std::string & cid, ax::NodeEditor::NodeId id,  NodeView * fw) {
    if (!isExpanded()) return 0;
    if (! isInContext(cid)) return 0;

    auto pos = ed::GetNodePosition(id);
    auto size = ed::GetNodeSize(id);

    ContextParam & node_param = m_params[cid];

    const Vec2d & g_pos = node_param.position;
    const Vec2d & g_size = node_param.size;

    if (pos[0]<g_pos[0]) return 0;
    if (pos[0]+size[0]>g_pos[0]+g_size[0]) return 0;
    if (pos[1]<g_pos[1]) return 0;
    if (pos[1]+size[1]>g_pos[1]+g_size[1]) return 0;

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

//void GroupNodeGui::group(const std::string & cid, ed::NodeId id, NodeView * fw) {
//    if (! isExpanded()) return;
//    if (! isInContext(cid)) return;

//    auto pos = ed::GetNodePosition(id);
//    auto size = ed::GetNodeSize(id);

//    ContextParam & node_param = m_params[cid];

//    const Vec2d & g_pos = node_param.position;
//    const Vec2d & g_size = node_param.size;

//    if (pos[0]<g_pos[0]) return;
//    if (pos[0]+size[0]>g_pos[0]+g_size[0]) return;
//    if (pos[1]<g_pos[1]) return;
//    if (pos[1]+size[1]>g_pos[1]+g_size[1]) return;

//    for (auto it=core::Context::getRootContext()->getGroups().cbegin();it!=core::Context::getRootContext()->getGroups().cend();it++) {
//        auto group_gui = (*it)->internalData().get_or_create<BaseNodeGui,GroupNodeGui>(*it);
//        if (group_gui==NULL) continue;
//        if (group_gui.get() == this) continue;

////        std::cout << group_gui->getName() << " " << group_gui->getGroupId() << " == " << getName() << " " << getNodeId() << std::endl;
//        if (group_gui->getGroupId() != getNodeId()) continue;

//        if (group_gui->can_group(cid, id, fw)) {
//            group_gui->group(cid, id, fw);
//            return;
//        }
//    }

//    NodeActionGui * actiongui = id.AsPointer<NodeActionGui>();
//    if (!actiongui) return;
//    BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
//    if (!nodegui) return;

////    std::cout << "GROUP TO " << getName() << std::endl;

//    nodegui->group(getNodeId());
//}

void GroupNodeGui::drawPins(NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;
    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());

    float sz_in = 0;
    float sz_out = 0;
    float sz_inout = 0;

    ContextParam & node_param = m_params[fw->getContextId()];
    ImVec2 size(node_param.pin_size[0],node_param.size[1]);
    float pos_y = node_param.cursor_position[1] + node_param.header_size[1];

    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        if (it!=model_grouped_nodes.cbegin()) {
            ImGui::GetWindowDrawList()->AddRectFilled(
                    ImGui::GetCursorScreenPos(),
                    ImGui::GetCursorScreenPos() + ImVec2(node_param.pin_size[0], 0),
                    ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

            ImGui::Spacing();
        }

        auto gui = BaseNodeGui::get_or_create(*it);
//        if (gui==NULL) continue;

        drawPinsGroup(gui,fw,
                      node_param.cursor_position[0], pos_y,
                      size,
                      sz_in,sz_out,sz_inout);
    }

    double sizeX = std::max(sz_in + sz_out + 30, sz_inout);
    double sizeY = ImGui::GetCursorPosY() - (node_param.cursor_position[1] + node_param.header_size[1]);
    node_param.pin_size = Vec2d(sizeX,sizeY);
}

void GroupNodeGui::drawPinsGroup(BaseNodeGui::SPtr gui, NodeView * fw,float pos_x,float & pos_y,const ImVec2 & size,
                                                                  float & sz_in,
                                                                  float & sz_out,
                                                                  float & sz_inout) {


    if (NodeTaskGui::SPtr task_gui = std::dynamic_pointer_cast<NodeTaskGui>(gui)) {
        core::TaskNode::SPtr node = task_gui->getTask().lock();
        ImGui::SetCursorPos(ImVec2(pos_x,pos_y));

        if (fw->show_signals()) {
            for (auto it = node->getInputSignals().cbegin(); it != node->getInputSignals().cend(); it++) {
                core::BaseSignalIn::SPtr link = *it;
                if (! link->isExported()) continue;
                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link,gui.get());
                float calc = data_link->draw(fw, size.x);
                sz_in = std::max(sz_in, calc);
            }

            float pos_y_signal = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(pos_x,pos_y));

            for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
                core::BaseSignalOut::SPtr link = *it;
                if (! link->isExported()) continue;
                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link,gui.get());
                float calc = data_link->draw(fw,size.x);
                sz_out = std::max(sz_out,calc);
            }

            pos_y = std::max(pos_y_signal, ImGui::GetCursorPosY());
        }

        if (fw->show_data_links()) {
            ImGui::SetCursorPos(ImVec2(pos_x,pos_y));

            for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
                core::BaseDataLinkInOut::SPtr link = *it;
                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link,gui.get());
                float calc = data_link->draw(fw,size.x);
                sz_inout = std::max(sz_inout,calc);
            }

            pos_y = ImGui::GetCursorPosY();

            for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
                core::BaseParameter::SPtr link = *it;

                if (link->hasFlag(core::BaseParameter::EXPORT_IN)) {
                    ParamInPin::SPtr data_link = link->internalData().get_or_create<ParamInPin, ParamInPin>(link,gui.get());
                    float calc = data_link->draw(fw, size.x);
                    sz_in = std::max(sz_in, calc);
                }
            }
            for (auto it = node->getDataListInput().cbegin(); it != node->getDataListInput().cend(); it++) {
                core::BaseDataListInput::SPtr link = *it;
                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, DataListInputPin>(link,gui.get());
                float calc = data_link->draw(fw, size.x);
                sz_in = std::max(sz_in, calc);
            }
            for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
                core::BaseDataLinkIn::SPtr link = *it;
                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link,gui.get());
                float calc = data_link->draw(fw,size.x);
                sz_in = std::max(sz_in,calc);
            }

            float height_in = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(pos_x,pos_y));

            for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
                core::BaseParameter::SPtr link = *it;

                if (link->hasFlag(core::BaseParameter::EXPORT_OUT)) {
                    ParamOutPin::SPtr data_link = link->internalData().get_or_create<ParamOutPin, ParamOutPin>(link,gui.get());
                    float calc = data_link->draw(fw, size.x);
                    sz_out = std::max(sz_out, calc);
                }
            }

            for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
                core::BaseDataLinkOut::SPtr link = *it;
                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link,gui.get());
                float calc = data_link->draw(fw,size.x);
                sz_out = std::max(sz_out,calc);
            }

            pos_y = std::max(height_in, ImGui::GetCursorPosY());
        }
    } else if (DataNodeGui::SPtr data_gui = std::dynamic_pointer_cast<DataNodeGui>(gui)) {
        core::BaseDataNode::SPtr data = data_gui->getData().lock();
        if(! data) return;

        //pins
        PinIn::SPtr pin_in = data->internalData().get_or_create<PinIn>(data_gui.get(),data_gui.get());
        PinOut::SPtr pin_out = data->internalData().get_or_create<PinOut>(data_gui.get(),data_gui.get());
//        ContextParam & node_param = m_params[fw->getContextId()];
//        ImVec2 size(node_param.size[0],node_param.size[1]);

        bool valid = data->isValid();
        int valid_alpha = (valid) ? VALID_ALPHA*2 : INVALID_ALPHA*2;//why do we need to multi by 2 ?

//        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
//                                   node_param.cursor_position[1]));

        pin_in->draw(fw,valid,valid_alpha);

        ImGui::SameLine();
        ImGui::Text("%s",data->getName().c_str());
//        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0] + node_param.size[0] - 25,
//                                   node_param.cursor_position[1]));
        ImGui::SameLine();

        pin_out->draw(fw,valid,valid_alpha);

//        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
//                                   node_param.cursor_position[1] + node_param.header_size[1]));

//        float sz_in = 0;
//        double pos_y_in = ImGui::GetCursorPosY();
//        for (auto it = data->getParams().cbegin(); it != data->getParams().cend(); it++) {
//            core::BaseParameter::SPtr param = *it;
//            if (param->hasFlag(core::BaseParameter::EXPORT_IN)) {
//                ParamInPin::SPtr data_link = param->internalData().get_or_create<ParamInPin, ParamInPin>(param,this);
//                float calc = data_link->draw(fw, 0);
//                sz_in = std::max(sz_in, calc);
//            }
//        }

//        float sz_out = 0;
//        ImGui::SetCursorPosY(pos_y_in);
//        for (auto it = data->getParams().cbegin(); it != data->getParams().cend(); it++) {
//            core::BaseParameter::SPtr param = *it;
//            if (param->hasFlag(core::BaseParameter::EXPORT_OUT)) {
//                ParamOutPin::SPtr data_link = param->internalData().get_or_create<ParamOutPin, ParamOutPin>(param,this);
//                float calc = data_link->draw(fw, size.x);
//                sz_out = std::max(sz_out, calc);
//            }
//        }

//        ImGui::GetWindowDrawList()->AddRectFilled(
//                ImGui::GetCursorScreenPos(),
//                ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
//        ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

//        node_param.pin_size = Vec2d(60,
//                                    ImGui::GetCursorPos().y - node_param.header_size[1] - node_param.cursor_position[1]);
    } else if (GroupNodeGui::SPtr node_gui = std::dynamic_pointer_cast<GroupNodeGui>(gui)) {
        std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node_gui->getNode().lock()->getId());

        for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
            auto gui = BaseNodeGui::get_or_create(*it);
            drawPinsGroup(gui,fw,
                          pos_x, pos_y,
                          size,
                          sz_in,sz_out,sz_inout);
        }

    }
}

void GroupNodeGui::draw_links(NodeView * fw) {
//    if (! isExpanded()) return;

    auto node = m_node.lock();
    if (!node) return;
    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());

    for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
        BaseNodeGui::SPtr gui = (*it)->internalData().get<BaseNodeGui>();
        if (! gui) continue;

        if (fw->getContextId().empty()) gui->draw_links(fw);
        else if (gui->isInContext(fw->getContextId())) gui->draw_links(fw);
    }
}

//void GroupNodeGui::groupNodes(NodeView * fw, size_t nodeid, std::set<core::BaseNode::SPtr> & model_grouped_nodes) {
//    if (isGrouped()) return;

//    ax::NodeEditor::Detail::Node * gui_node = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNode(getId());
//    std::vector<ax::NodeEditor::Detail::Node * > grouped_nodes;
//    gui_node->GetGroupedNodes(grouped_nodes);

//    std::set<core::BaseNode::SPtr> gui_grouped_nodes;
//    for (unsigned i=0;i<grouped_nodes.size();i++) {
//        NodeActionGui * action = grouped_nodes[i]->m_ID.AsPointer<NodeActionGui>();
//        if (BaseNodeGui * gui = dynamic_cast<BaseNodeGui*>(action)) {
//            gui_grouped_nodes.insert(gui->getNode().lock());
//        }
//    }



//    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
//        auto n=gui_grouped_nodes.find(*it);
//        if (n==gui_grouped_nodes.cend()) {
//            std::cerr << "Ungroup " << (*it)->getName() << std::endl;
//            (*it)->clearGroup();
//        }
//    }

//    for (auto it = gui_grouped_nodes.cbegin();it != gui_grouped_nodes.cend();it++) {
//        auto n=model_grouped_nodes.find(*it);
//        if (n==model_grouped_nodes.cend()) {
//            std::cerr << "Group " << (*it)->getName() << std::endl;
//            (*it)->setGroup(nodeid);
//        }
//    }

//}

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

    node_param.header_size = Vec2d(sx,
                                   ImGui::GetCursorPos().y - node_param.cursor_position[1]);
}

class GroupMenu : public ActionMenuNodeDrawer {
public:

    bool accept(core::BaseNode::SPtr n) override { return std::dynamic_pointer_cast<core::GroupNode>(n) != NULL; }

    BaseWidgetData::SPtr draw_tree(core::BaseNode::SPtr node) override {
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
