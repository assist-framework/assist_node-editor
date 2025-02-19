#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/ParamInternalData.h>
#include <assist/visual/WidgetNodeConfig.h>

namespace assist::visual {

void NodeTaskGui::resizeAction(NodeView * fw) {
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
//            ImVec2 nodePos = ed::GetNodePosition(m_ID);
//            ImVec2 nodeSize = ed::GetNodeSize(m_ID);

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

//            m_node->resize(cid, size[0], size[1]);
}

void NodeTaskGui::menuAction(NodeView * /*fw*/) {
    if (ImGui::BeginPopup("Node Menu")) {
        ImGui::Text("%s",m_node.lock()->getName().c_str());
        ImGui::Separator();

        ActionMenuFactory::draw_as_tree(m_node.lock());

        ImGui::EndPopup();
    }
}

void NodeTaskGui::doubleClickAction(NodeView * /*fw*/) {
    auto backend = core::Context::getRootContext()->internalData().get_or_create<visual::Backend>();
    BaseWidget::SPtr widget(new WidgetNodeConfig(getNode()));
    backend->getActiveWindow()->addPopupWidget(widget, getTask().lock()->getName());
}

void NodeTaskGui::drawHeader(NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;

//    auto size = ed::GetNodeSize(getId());

    ContextParam & node_param = m_params[fw->getContextId()];
    std::string taskType = //std::string("TaskNode<") +
                           node->getClassName()
                           //+ std::string(">")
                           ;

    double name_size = ImGui::CalcTextSize(node->getName().c_str()).x;
    double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;


    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0] + node_param.size[0] * 0.5 - name_size * 0.5,
                               node_param.cursor_position[1]));

    ImGui::TextUnformatted(node->getName().c_str());

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0] + node_param.size[0] * 0.5 - class_template_size * 0.5,
                               node_param.cursor_position[1] + 15));
    ImGui::TextUnformatted(taskType.c_str());

    ImGui::Spacing();
    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    node_param.header_size = Vec2d(std::max(name_size,class_template_size),
                                   ImGui::GetCursorPos().y - node_param.cursor_position[1]);
}

void NodeTaskGui::drawPins(NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;

//    ImGui::Spacing();
    ContextParam & node_param = m_params[fw->getContextId()];
    ImVec2 size(node_param.size[0],node_param.size[1]);

    node_param.pin_size = Vec2d(0,0);

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                               node_param.cursor_position[1] + node_param.header_size[1]));

    float sz_in = 0;
    float sz_out = 0;
    float sz_inout = 0;

    double pos_y = ImGui::GetCursorPosY();
    if (fw->show_signals()) {
        bool has_signal = false;

        for (auto it = node->getInputSignals().cbegin(); it != node->getInputSignals().cend(); it++) {
            core::BaseSignalIn::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link,this);
            float calc = data_link->draw(fw, size.x);
            sz_in = std::max(sz_in, calc);
            has_signal = true;
        }

        double pos_y_signal = ImGui::GetCursorPosY();
        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y));

        for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
            core::BaseSignalOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link,this);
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
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link,this);
            float calc = data_link->draw(fw,size.x);
            sz_inout = std::max(sz_inout,calc);
        }

        double pos_y_inout = ImGui::GetCursorPosY();

        for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
            core::BaseParameter::SPtr param = *it;
            if (! is_hidden(param.get())) continue;

            ParamInPin::SPtr data_link = param->internalData().get_or_create<ParamInPin, ParamInPin>(param,this);
            float calc = data_link->draw(fw, size.x);
            sz_in = std::max(sz_in, calc);
        }
        for (auto it = node->getDataListInput().cbegin(); it != node->getDataListInput().cend(); it++) {
            core::BaseDataListInput::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, DataListInputPin>(link,this);
            float calc = data_link->draw(fw, size.x);
            sz_in = std::max(sz_in, calc);
        }

        for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
            core::BaseDataLinkIn::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link,this);
            float calc = data_link->draw(fw,size.x);
            sz_in = std::max(sz_in,calc);
        }

        double height_in = ImGui::GetCursorPosY();
        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y_inout));

        for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
            core::BaseParameter::SPtr param = *it;
            if (! is_hidden(param.get())) continue;

            ParamOutPin::SPtr data_link = param->internalData().get_or_create<ParamOutPin, ParamOutPin>(param,this);
            float calc = data_link->draw(fw, size.x);
            sz_out = std::max(sz_out, calc);
        }

        for (auto it=node->getDataOut().cbegin();it!=node->getDataOut().cend();it++) {
            core::BaseDataOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link,this);
            float calc = data_link->draw(fw,size.x);
            sz_out = std::max(sz_out,calc);
        }

        for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
            core::BaseDataLinkOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link,this);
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

        m_task_hovered = NULL;
        for(unsigned t=0;t<node->getTasks().size();t++) {
            core::LocalTask* task = node->getTasks()[t].get();
            double name_size = ImGui::CalcTextSize(task->getName().c_str()).x;

            ImGuiID id = (long) task;
            ImGui::PushID(id);
            bool selected = false;
            ImGui::SetCursorPosX(node_param.cursor_position[0]);
            ImGui::Selectable("",&selected, 0, ImVec2(name_size,0));
            ImGui::SameLine();
            if (ImGui::IsItemHovered()) m_task_hovered = task;
            ImGui::SetCursorPosX(node_param.cursor_position[0]);
            if (task->isValid())
                ImGui::TextColored(ImVec4(0,250,0,255), "%s", task->getName().c_str());
            else
                ImGui::TextColored(ImVec4(250,0,0,255), "%s", task->getName().c_str());
            ImGui::PopID();
        }
    }

    double sizeX = std::max(sz_in + sz_out + 100, sz_inout + 70);
    node_param.pin_size = Vec2d(sizeX,ImGui::GetCursorPosY() - pos_y);
}

void NodeTaskGui::update_links() {
    auto node = m_node.lock();
    if (!node) return;

    for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
        core::BaseParameter::SPtr param = *it;
        ParamInPin::SPtr pin_in = param->internalData().get_or_create<ParamInPin,ParamInPin>(param,this);
        pin_in->update_links();

        ParamOutPin::SPtr pin_out = param->internalData().get_or_create<ParamOutPin,ParamOutPin>(param,this);
        pin_out->update_links();
    }

    for (auto it=node->getDataOut().cbegin();it!=node->getDataOut().cend();it++) {
        core::BaseDataOut::SPtr link = *it;
        DataOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link,this);
        data_link->update_links();
    }

    for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
        core::BaseDataLinkInOut::SPtr link = *it;
        DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link,this);
        data_link->update_links();
    }

    for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        core::BaseDataLinkIn::SPtr link = *it;
        DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link,this);
        data_link->update_links();
    }

    for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
       core::BaseDataLinkOut::SPtr link = *it;
        DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link,this);
        data_link->update_links();
    }

    for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
        core::BaseDataListInput::SPtr link = *it;
        DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link,this);
        data_link->update_links();
    }

    for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
        core::BaseSignalIn::SPtr link = *it;
        SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link,this);
        data_link->update_links();
    }

    for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
        core::BaseSignalOut::SPtr link = *it;
        SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link,this);
        data_link->update_links();
    }
}

void NodeTaskGui::getLinks(std::vector<LinkGui*> & c) {
    auto node = m_node.lock();
    if (!node) return;

    for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
        core::BaseParameter::SPtr param = *it;
        ParamInPin::SPtr pin_in = param->internalData().get_or_create<ParamInPin,ParamInPin>(param,this);
        pin_in->getLinks(c);

        ParamOutPin::SPtr pin_out = param->internalData().get_or_create<ParamOutPin,ParamOutPin>(param,this);
        pin_out->getLinks(c);
    }

    for (auto it=node->getDataOut().cbegin();it!=node->getDataOut().cend();it++) {
        core::BaseDataOut::SPtr link = *it;
        DataOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link,this);
        data_link->getLinks(c);
    }

    for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
        core::BaseDataLinkInOut::SPtr link = *it;
        DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link,this);
        data_link->getLinks(c);
    }

    for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        core::BaseDataLinkIn::SPtr link = *it;
        DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link,this);
        data_link->getLinks(c);
    }

    for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
       core::BaseDataLinkOut::SPtr link = *it;
        DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link,this);
        data_link->getLinks(c);
    }

    for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
        core::BaseDataListInput::SPtr link = *it;
        DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link,this);
        data_link->getLinks(c);
    }

    for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
        core::BaseSignalIn::SPtr link = *it;
        SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link,this);
        data_link->getLinks(c);
    }

    for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
        core::BaseSignalOut::SPtr link = *it;
        SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link,this);
        data_link->getLinks(c);
    }
}

void NodeTaskGui::draw_resize(NodeView * fw) {
    ed::NodeId resize_id(&m_resize);
    if (ed::IsNodeSelected(resize_id)) {
        ed::SelectNode(getId(),true);
        ed::DeselectNode(resize_id);
    }

    const float RESIZE_PADDING = fw->get_resizePadding();

    ed::SetNodePosition(resize_id, ed::GetNodePosition(getId())+ ImVec2(-RESIZE_PADDING,-RESIZE_PADDING)*0.5);

    ed::PushStyleColor(ed::StyleColor_GroupBorder, ImColor(0, 0, 0, 0));
    ed::PushStyleColor(ed::StyleColor_GroupBg, ImColor(0, 0, 0,0));
    ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 0);
//    ed::PushStyleColor(ed::StyleColor_NodeBg, ImColor(0, 0, 0,0));
//    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0);
    ed::BeginNode(resize_id);

    auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNodeBuilder();
    builder.m_IsGroup = true;

    Vec2d size = getSize(fw->getContextId());

    double w = std::max((double) size[0]+RESIZE_PADDING,m_minimum_size[0]);
    double h = std::max((double) size[1]+RESIZE_PADDING,m_minimum_size[1]);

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

void NodeTaskGui::draw(NodeView * fw) {
    ContextParam & node_param = m_params[fw->getContextId()];

//    auto alpha = fw->p_alpha.getValue();
    Vec4f c = fw->getColor(getId());

    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

    ed::BeginNode(m_ID);

    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));
    ImVec2 posc = ImGui::GetCursorPos();
    node_param.cursor_position = Vec2d(posc.x,posc.y);
    ImGui::Dummy(ImVec2(node_param.size[0],node_param.size[1]));

    drawHeader(fw);
    drawPins(fw);

//    double header_height = ImGui::GetCursorPos().y - posc.y;
//    ImVec2 posHeader = ImVec2(node_param.position[0],node_param.position[1]);//ImGui::GetCursorPos();

    ImVec2 minimumSize = ImVec2(std::max(node_param.header_size[0],node_param.pin_size[0]),
                                node_param.header_size[1]+node_param.pin_size[1]);
    if (node_param.size[0]<minimumSize[0]) node_param.size[0] = minimumSize[0];
    if (node_param.size[1]<minimumSize[1]) node_param.size[1] = minimumSize[1];

    m_minimum_size = Vec2d(minimumSize.x,minimumSize.y);

    Vec2d & widget_size = node_param.widget_size;
    widget_size[0] = node_param.size[0];
    widget_size[1] = node_param.size[1] - node_param.header_size[1] - node_param.pin_size[1];

    if (getWidget() && node_param.widget_size[1]>=20) {
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }


    ImGui::Dummy(ImVec2(node_param.widget_size[0],node_param.widget_size[1]));

    ed::EndNode();

    ImGui::PopStyleVar();
    ed::PopStyleColor();

////    m_resize.resize(d_size.getValue());
//    if (getResize()!=NULL)
//        getResize()->draw(cid,fw);
    draw_resize(fw);
}

BaseWidget::SPtr NodeTaskGui::getWidget() {
    auto data = getNode().lock();
    if (!data) return NULL;

    BaseWidget::SPtr widget = data->internalData().get<BaseWidget>();
    if (widget==NULL) {
        widget = WidgetFactory::getFactory()->create(data);
        if (widget == NULL) return NULL;
        data->internalData().set<BaseWidget>(widget);
    }
    return widget;
}

void NodeTaskGui::renderWidget(int tabs_y, NodeView * fw) {
    auto n = getNode().lock();
    if (n == NULL) return;
    if (n->internalData().has<HideWidget>()) return;

    ContextParam & node_param = m_params[fw->getContextId()];
    Vec2d widget_size = node_param.widget_size;
    if (widget_size[1]<=20) return;

    //these infos should not depend on the view since they may be shared byu other node editors
    Vec2d widget_pos;
    widget_pos[0] = node_param.position[0] + 6;
    widget_pos[1] = node_param.position[1] + node_param.header_size[1] + node_param.pin_size[1] + 16;

    auto view_rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
    if (! view_rect.Overlaps(ImRect(widget_pos[0],
                                    widget_pos[1],
                                    widget_pos[0]+widget_size[0],
                                    widget_pos[1]+widget_size[1]))) return;

    BaseWidget::SPtr widget = getWidget();
    if (widget==NULL) return;

    if (widget_size[1]<=widget->getMinimumHeight()) return;

    ImVec2 posNow = ImGui::GetCursorPos();

    double pos_x = (widget_pos[0] - view_rect.Min.x)/ed::GetCurrentZoom();
//    double pos_y = ed::CanvasToScreen(ImVec2(m_widget_pos_x,m_widget_pos_y)).y - screen_y;
    double pos_y = (widget_pos[1] - view_rect.Min.y)/ed::GetCurrentZoom() + tabs_y;
    double width = widget_size[0]/ed::GetCurrentZoom();
    double height = widget_size[1]/ed::GetCurrentZoom();

    ImGui::SetCursorPos(ImVec2(pos_x,pos_y));

    ImGuiID id((long) widget.get());
    ImGui::BeginChild(id, ImVec2(width,height));
        ImGui::SetWindowFontScale(1/ed::GetCurrentZoom());
        widget->draw_widget(width-6,height-6);
        ImGui::SetWindowFontScale(1);
    ImGui::EndChild();

    ImGui::SetCursorPos(posNow) ;
}


void NodeTaskGui::dragAction(NodeView * fw) {
    auto pos = ed::GetNodePosition(getId());
    setPosition(fw->getContextId(),pos.x,pos.y);

    ImGuiIO& io = ImGui::GetIO();
    if (io.MouseReleased[ImGuiMouseButton_Left]) fw->do_group_or_ungroup(getId());
    else fw->try_group_or_ungroup(getId());
}

template<class T>
inline void savePinExport(const T & it, core::helper::TreeElement::SPtr e) {
    if (it->internalData().template has<visual::ParamExportIn>()) {
        auto child = core::helper::TreeElement::create("ParamExportIn");
        child->setAttribute("name",it->getName());
        e->insertEndChild(child);
    }

    if (it->internalData().template has<ParamExportOut>()) {
        auto child = core::helper::TreeElement::create("ParamExportOut");
        child->setAttribute("name",it->getName());
        e->insertEndChild(child);
    }

    if (it->internalData().template has<LinkHideIn>()) {
        auto child = core::helper::TreeElement::create("LinkHideIn");
        child->setAttribute("name",it->getName());
        e->insertEndChild(child);
    }

    if (it->internalData().template has<LinkHideOut>()) {
        auto child = core::helper::TreeElement::create("LinkHideOut");
        child->setAttribute("name",it->getName());
        e->insertEndChild(child);
    }
}


void NodeTaskGui::save_pin_export(core::helper::TreeElement::SPtr e) {
    auto node = getTask().lock();
    if (! node) return;

    for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
        savePinExport(*it,e);
    }

    for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
        savePinExport(*it,e);
    }

    for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        savePinExport(*it,e);
    }

    for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
        savePinExport(*it,e);
    }

    for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
        savePinExport(*it,e);
    }

    for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
        savePinExport(*it,e);
    }

    for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
        savePinExport(*it,e);
    }
}

}
