#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>

namespace assist::visual {

void GroupNodeGui::resizeAction(const std::string & cid,NodeView * /*fw*/) {
    ImGuiIO& io = ImGui::GetIO();

    auto it=m_params.find(cid);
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

void GroupNodeGui::dragAction(const std::string & cid,NodeView * /*fw*/) {
    auto prev_pos = getPosition(cid);
    auto pos = ed::GetNodePosition(getId());
    setPosition(cid,pos.x,pos.y);

    Vec2d translation_vec = Vec2d(pos.x,pos.y) - prev_pos;

    auto node = m_node.lock();
    if (!node) return;
    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());

    for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
        auto gui = BaseNodeGui::get_or_create((*it));
        if (gui==NULL) continue;
        gui->translate(cid,translation_vec);
    }
}

void GroupNodeGui::draw(const std::string & cid,NodeView * fw) {
    ed::PushStyleColor(ed::StyleColor_GroupBorder, ImColor(255, 0, 0, 0));
    ed::PushStyleColor(ed::StyleColor_GroupBg, ImColor(0, 0, 0,0));
    ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 1);
//    ed::PushStyleColor(ed::StyleColor_NodeBg, ImColor(0, 0, 0,0));
//    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0);

    ContextParam & node_param = m_params[cid];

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

    ImVec2 minimumSize = ImVec2(std::max(node_param.header_size[0],node_param.pin_size[0]),
                                node_param.header_size[1]+node_param.pin_size[1]);
    if (node_param.size[0]<minimumSize[0]) node_param.size[0] = minimumSize[0];
    if (node_param.size[1]<minimumSize[1]) node_param.size[1] = minimumSize[1];

    m_minimum_size = minimumSize;

//    ed::Group(size_resize);
//    ImVec2 posHeader = ImGui::GetCursorScreenPos();
//    ImGui::Dummy(size_resize);
//    builder.m_GroupBounds = ImRect(posHeader, posHeader + size_resize);
//    builder.m_GroupBounds.Floor();

    ed::EndNode();
//	ImGui::PopStyleVar();
    ed::PopStyleColor();
    ed::PopStyleColor();
    ed::PopStyleVar();

    if (isExpanded()) {
        draw_resize(cid,fw);
        show_nodes(fw);
    } else {
        drawPins(fw);
    }
}

void GroupNodeGui::draw_resize(const std::string & cid, NodeView * fw) {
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

    Vec2d size = getSize(cid);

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
        if (fw->getContextId().empty()) gui->draw(fw->getContextId(),fw);
        else if (gui->isInContext(fw->getContextId())) gui->draw(fw->getContextId(),fw);
    }


}

bool GroupNodeGui::can_group(const std::string & cid, Vec2d pos, Vec2d size,  NodeView * /*fw*/) {
    ContextParam & node_param = m_params[cid];

    const Vec2d & g_pos = node_param.position;
    const Vec2d & g_size = node_param.size;

    if (pos[0]<g_pos[0]) return false;
    if (pos[0]+size[0]>g_pos[0]+g_size[0]) return false;
    if (pos[1]<g_pos[1]) return false;
    if (pos[1]+size[1]>g_pos[1]+g_size[1]) return false;

    return true;
}

void GroupNodeGui::drawPins(NodeView * fw) {
    return;
    auto node = m_node.lock();
    if (!node) return;
    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());

    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = BaseNodeGui::get_or_create(*it);
        if (gui==NULL) continue;

        core::TaskNode::SPtr node = std::dynamic_pointer_cast<core::TaskNode>(gui->getNode().lock());
        if (!node) continue;

    //    ImGui::Spacing();
        ContextParam & node_param = m_params[fw->getContextId()];
        ImVec2 size(node_param.size[0],node_param.size[1]);

        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                                   node_param.cursor_position[1] + node_param.header_size[1]));

        float sz_in = 0;
        float sz_out = 0;
        float sz_inout = 0;

        double pos_y = ImGui::GetCursorPosY();
        if (fw->show_signals()) {
            bool has_signal = false;

            for (auto it = node->getInputSignals().cbegin(); it != node->getInputSignals().cend(); it++) {
                core::SignalIn::SPtr link = *it;
                if (! link->isExported()) continue;
                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link,gui.get());
                float calc = data_link->draw(fw, size.x);
                sz_in = std::max(sz_in, calc);
                has_signal = true;
            }

            double pos_y_signal = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y));

            for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
                core::BaseSignalOut::SPtr link = *it;
                if (! link->isExported()) continue;
                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link,gui.get());
                float calc = data_link->draw(fw,size.x);
                sz_out = std::max(sz_out,calc);
                has_signal = true;
            }

            double y_signal_out = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],std::max(pos_y_signal,y_signal_out)));
            if (has_signal) {
                ImGui::GetWindowDrawList()->AddRectFilled(
                        ImGui::GetCursorScreenPos(),
                        ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
                        ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

                ImGui::Spacing();
            }
        }

        if (fw->show_data_links()) {
            for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
                core::BaseDataLinkInOut::SPtr link = *it;
                NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link,gui.get());
                float calc = data_link->draw(fw,size.x);
                sz_inout = std::max(sz_inout,calc);
            }

            double pos_y_inout = ImGui::GetCursorPosY();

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

            double height_in = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y_inout));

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

            double height_out = ImGui::GetCursorPosY();
            ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],std::max(height_in,height_out)));
        }

        if (fw->show_tasks()) {
            ImGui::GetWindowDrawList()->AddRectFilled(
                    ImGui::GetCursorScreenPos(),
                    ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

//            m_task_hovered = NULL;
            for(unsigned t=0;t<node->getTasks().size();t++) {
                core::LocalTask* task = node->getTasks()[t].get();
                double name_size = ImGui::CalcTextSize(task->getName().c_str()).x;

                bool selected = false;
                ImGui::SetCursorPosX(node_param.cursor_position[0]);
                ImGui::Selectable("",&selected, 0, ImVec2(name_size,0));
                ImGui::SameLine();
//                if (ImGui::IsItemHovered()) m_task_hovered = task;
                ImGui::SetCursorPosX(node_param.cursor_position[0]);
                if (task->isValid())
                    ImGui::TextColored(ImVec4(0,250,0,255), "%s", task->getName().c_str());
                else
                    ImGui::TextColored(ImVec4(250,0,0,255), "%s", task->getName().c_str());
            }
        }

        double sizeX = std::max(sz_in + sz_out + 100, sz_inout + 70);
        node_param.pin_size = Vec2d(sizeX,ImGui::GetCursorPosY() - pos_y);
    }
}

void GroupNodeGui::draw_links(const std::string & cid, NodeView * fw) {
    if (! isExpanded()) return;

    auto node = m_node.lock();
    if (!node) return;
    std::set<core::BaseNode::SPtr> model_grouped_nodes = core::Context::getRootContext()->getGroupedNodes(node->getId());

    for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
        BaseNodeGui::SPtr gui = (*it)->internalData().get<BaseNodeGui>();
        if (! gui) continue;

        if (cid.empty()) gui->draw_links(cid,fw);
        else if (gui->isInContext(cid)) gui->draw_links(cid,fw);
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

//    double name_size = ImGui::CalcTextSize(node->getName().c_str()).x;
    double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;


//    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0] + node_param.size[0] * 0.5 - name_size * 0.5,
//                               node_param.cursor_position[1]));

//    ImGui::TextUnformatted(node->getName().c_str());

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                               node_param.cursor_position[1]));
    ImGui::TextUnformatted(taskType.c_str());

//    ImGui::Spacing();
//    ImGui::GetWindowDrawList()->AddRectFilled(
//            ImGui::GetCursorScreenPos(),
//            ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
//            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    node_param.header_size = Vec2d(class_template_size,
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
            if (ImGui::MenuItem("Expand")) {
                node_gui->expand();
            }
        } else {
            if (ImGui::MenuItem("Group")) {
                node_gui->group();
            }
        }

        return NULL;
    }

};

int menu_node = ActionMenuFactory::ActionMenuCreator()
.add_menu_node<GroupMenu>()
;

}
