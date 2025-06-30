#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/internaldata/InternalDataHelp.h>
#include <assist/visual/VisualFactory.h>

namespace assist::visual {

void NodeTaskGui::drawTreeMenu(NodeView * /*fw*/) {
    auto task = getTask().lock();
    if (!task) return;

    TreeViewFactory::draw(task);
}

inline void fill_signal_message(std::stringstream & msg, core::BaseSignalOut * sig) {
    msg << sig->getName() << std::endl;

    if (sig->getRequirements().size()) {
        msg << "\t-Test Requirement on :" << std::endl;
        for (auto req: sig->getRequirements()) {
            msg << "\t  *" << req->getClassName() << std::endl;
        }
    }

    if (sig->getTaskInputs().size()) {
        msg << "\t-Notify Inputs on :" << std::endl;
        for (auto req: sig->getTaskInputs()) {
            msg << "\t  *" << req->getClassName() << std::endl;
        }
    }

    if (sig->getExecMap().size()) {
        msg << "\t-Exec :" << std::endl;
        for (auto in: sig->getExecMap()) {
            for (auto t : in.second) {
                msg << "\t  *" << t->getName() << std::endl;
            }
        }
    }
    msg << std::endl;
}

void NodeTaskGui::showlocalTaskInsights(core::LocalTask * task) {
    std::stringstream msg;
    msg << task->getName() << std::endl;
    msg << "Nb exec : " << task->getNumberOfExecution() << std::endl;
    msg << "****************************" << std::endl;

//    for (auto it = task->getOutputSignals().cbegin();it!=task->getOutputSignals().cend();it++) {
    fill_signal_message(msg,&task->signal_task_validation);
    fill_signal_message(msg,&task->signal_task_invalidation);
//    }

    ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
    float padding = ImGui::GetTextLineHeight() ;

    ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetMousePos() + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), ImGui::GetMousePos() + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                              ImColor(122, 86, 86), padding*0.2);
    ImGui::GetWindowDrawList()->AddText(ImGui::GetMousePos()+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );
}


void NodeTaskGui::showTaskNodeInsights(core::TaskNode * task) {
    std::stringstream msg;
    msg << core::helper::NameDecoder::decodeFullClassName(task->getTypeInfo()) << std::endl;

    auto help = task->internalData().get_or_create<visual::InternalDataHelp>();
    if (help) {
        msg << "-----------NOTE-----------" << std::endl;
        msg << help->d_help.getValue() << std::endl;
    }

    msg << "****************************" << std::endl;

    for (auto it = task->getOutputSignals().cbegin();it!=task->getOutputSignals().cend();it++) {
        fill_signal_message(msg,(*it).get());
    }

    ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
    float padding = ImGui::GetTextLineHeight() ;

    ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetMousePos() + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), ImGui::GetMousePos() + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                              ImColor(122, 86, 153), padding*0.2);
    ImGui::GetWindowDrawList()->AddText(ImGui::GetMousePos()+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );
}

void NodeTaskGui::showInsight(std::chrono::system_clock::time_point & beginHooverTime,void * & hoover) {
    if (getHoveredTask()) {
        if (getHoveredTask() != hoover) {
            beginHooverTime = std::chrono::system_clock::now();
            hoover = getHoveredTask();
            return;
        }

        if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - beginHooverTime).count() > HOVER_TIME)
        {
            showlocalTaskInsights(getHoveredTask());
        }
    } else {
        core::TaskNode::SPtr task = m_node.lock();
        if (task == NULL) return;

        if (task.get() != hoover) {
            beginHooverTime = std::chrono::system_clock::now();
            hoover = task.get();
            return;
        }

        if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - beginHooverTime).count() > HOVER_TIME)
        {
            showTaskNodeInsights(task.get());
        }
    }
}

const char * NodeTaskGui::getName() {
    core::BaseNode::WPtr delNode = getNode();
    auto n = delNode.lock();
    if (!n) return "???";
    return n->getName();
}

void NodeTaskGui::deleteNode() {
    core::BaseNode::WPtr delNode = getNode();
    auto n = delNode.lock();
    if (!n) return;

    core::Context::getRootContext()->delNode(n);

    // core::helper::Scheduler::executeLater([delNode](){
    //     auto n = delNode.lock();
    //     if (!n) return;

    //     core::Context::getRootContext()->delNode(n);
    // });
}

core::BaseNode::SPtr NodeTaskGui::duplicate(NodeView * fw) {
    auto n = getNode().lock();
    if (!n) return NULL;

    core::BaseObjectDescription currObject;
    currObject.className = n->getClassName();
    currObject.templateName = n->getTemplateName();

    auto res = core::ObjectFactory::create(&currObject);

    if (res) {
        //copy params
        for(auto param : n->getParams()) {
            if (param->getName()!=std::string("name"))
                res->setParam(param->getName(),param->getValueString());
        }
    }

    BaseNodeGui::SPtr internalData = NodeGuiFactory::create(res);
    if (internalData) {
        internalData->setPosition(fw->getContextId(),getPosition(fw->getContextId()) + Vec2d(50,0));
    }

    return res;
}

void NodeTaskGui::resizeAction(NodeView * fw) {
    auto it=m_params.find(fw->getContextId());
    if (it == m_params.cend()) return;
    ContextParam & params = it->second;

    Vec2d & pos = params.position;
    Vec2d & size = params.size;
    ImVec2 mouse_pos = ed::ScreenToCanvas(ImGui::GetMousePos());

    if (m_resize.m_resizing[0]) {
        size[0] = pos[0] - mouse_pos[0]  + size[0];
        pos = Vec2d(mouse_pos[0],pos[1]);
    }

    if (m_resize.m_resizing[1]) {
        size[1] = pos[1] - mouse_pos[1] + size[1];
        pos = Vec2d(pos[0],mouse_pos[1]);
    }

    if (m_resize.m_resizing[2]) {
        size[0] = mouse_pos[0] - pos[0];
    }

    if (m_resize.m_resizing[3]) {
        size[1] = mouse_pos[1] - pos[1];
    }

    if (size[0] < m_header_size[0]) size[0] = m_header_size[0];
    if (size[1] < m_header_size[1]) size[1] = m_header_size[1];
}

void NodeTaskGui::menuAction(NodeView * /*fw*/) {
    auto node = m_node.lock();
    if (!node) return;

    if (ImGui::BeginPopup("Node Menu")) {
        ImGui::Text("%s",m_node.lock()->getName());
        ImGui::Separator();

        if (ImGui::TreeNode("Params")) {
            // for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
            //     ImGui::Checkbox()
            // }
            // ActionMenuFactory::draw_as_tree(m_node.lock());
            ImGui::TreePop();

            // for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
            //     savePinExport(*it,e);
            // }

            // for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
            //     savePinExport(*it,e);
            // }

            // for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
            //     savePinExport(*it,e);
            // }

            // for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
            //     savePinExport(*it,e);
            // }

            // for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
            //     savePinExport(*it,e);
            // }

            // for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
            //     savePinExport(*it,e);
            // }
        }

        ImGui::EndPopup();
    }
}

void NodeTaskGui::doubleClickAction(NodeView * /*fw*/) {
    // auto backend = core::Context::getRootContext()->internalData().get_or_create<visual::Backend>();
    // BaseWidget::SPtr widget(new WidgetNodeConfig(getNode()));
    // backend->getActiveWindow()->addPopupWidget(widget, getTask().lock()->getName());
}

float NodeTaskGui::drawHeader(float size) {
    auto node = m_node.lock();
    if (!node) return 0.0;

//    auto size = ed::GetNodeSize(getId());

    std::string taskType = node->getClassName();

    double name_size = ImGui::CalcTextSize(node->getName()).x;
    double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

    float px = ImGui::GetCursorPosX();
    ImGui::SetCursorPosX(px + (size - name_size) * 0.5);

    ImGui::TextUnformatted(node->getName());

    ImGui::SetCursorPosX(px + (size - class_template_size) * 0.5);
    ImGui::TextUnformatted(taskType.c_str());

    return std::max(name_size,class_template_size);
}

void NodeTaskGui::drawPins(NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;

//    ImGui::Spacing();
    ContextParam & node_param = m_params[fw->getContextId()];
    ImVec2 size(node_param.size[0],node_param.size[1]);

    ImVec2 posc = ImGui::GetCursorPos();

    float sz_in = 0;
    float sz_out = 0;
    float sz_inout = 0;

    ///INOUT
    if (fw->show_data_links()) {
        for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
            core::BaseDataLinkInOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
            float calc = data_link->draw(fw,size.x);
            sz_inout = std::max(sz_inout,calc);
        }
    }

    ///INPUT
    double pos_y = ImGui::GetCursorPosY();
    if (fw->show_signals()) {
        for (auto it = node->getInputSignals().cbegin(); it != node->getInputSignals().cend(); it++) {
            core::BaseSignalIn::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link);
            float calc = data_link->draw(fw, size.x);
            sz_in = std::max(sz_in, calc);
        }
    }

    if (fw->show_data_links()) {
        for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
            core::BaseDataLinkInOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
            float calc = data_link->draw(fw,size.x);
            sz_inout = std::max(sz_inout,calc);
        }

        for (auto it = node->getDataListInputs().cbegin(); it != node->getDataListInputs().cend(); it++) {
            core::BaseDataListInput::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, DataListInputPin>(link);
            float calc = data_link->draw(fw, size.x);
            sz_in = std::max(sz_in, calc);
        }

        for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
            core::BaseDataLinkIn::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
            float calc = data_link->draw(fw,size.x);
            sz_in = std::max(sz_in,calc);
        }
    }
    double pos_y_in = ImGui::GetCursorPosY();
    ImGui::SetCursorPosY(pos_y);

    ///OUTPUT
    if (fw->show_signals()) {
        for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
            core::BaseSignalOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
            float calc = data_link->draw(fw,size.x);
            sz_out = std::max(sz_out,calc);
        }
    }

    if (fw->show_data_links()) {
        for (auto it=node->getDataOuts().cbegin();it!=node->getDataOuts().cend();it++) {
            core::BaseDataOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
            float calc = data_link->draw(fw,size.x);
            sz_out = std::max(sz_out,calc);
        }

        for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
            core::BaseDataLinkOut::SPtr link = *it;
            if (! is_hidden(link.get())) continue;

            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
            float calc = data_link->draw(fw,size.x);
            sz_out = std::max(sz_out,calc);
        }
    }
    double pos_y_out = ImGui::GetCursorPosY();

    ImGui::SetCursorPosY(std::max(pos_y_in,pos_y_out));
    ImGui::Dummy(ImVec2(0,0));

    if (fw->show_tasks()) {
        ImGui::SetCursorPosX(posc.x);

        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
        ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);


        m_task_hovered = NULL;
        for(unsigned t=0;t<node->getTasks().size();t++) {
            core::LocalTask* task = node->getTasks()[t].get();
            double name_size = ImGui::CalcTextSize(task->getName()).x;

            ImGuiID id = (long) task;
            ImGui::PushID(id);
            bool selected = false;
            ImGui::SetCursorPosX(posc.x);
            ImGui::Selectable("",&selected, 0, ImVec2(name_size,0));
            ImGui::SameLine();
            if (ImGui::IsItemHovered()) m_task_hovered = task;
            ImGui::SetCursorPosX(posc.x);
            if (task->isValid())
                ImGui::TextColored(ImVec4(0,250,0,255), "%s", task->getName());
            else
                ImGui::TextColored(ImVec4(250,0,0,255), "%s", task->getName());
            ImGui::PopID();
        }
    }

    double sizeX = std::max(sz_in + sz_out + 100, sz_inout + 70);
    double sizeY = ImGui::GetCursorPosY() - pos_y;

    m_header_size[0] = std::max(m_header_size[0],sizeX);
    m_header_size[1] += sizeY;
}

void NodeTaskGui::update_links() {
    auto node = m_node.lock();
    if (!node) return;

    for (auto it=node->getDataOuts().cbegin();it!=node->getDataOuts().cend();it++) {
        core::BaseDataOut::SPtr link = *it;
        DataOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
        data_link->update_links();
    }

    for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
        core::BaseDataLinkInOut::SPtr link = *it;
        DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
        data_link->update_links();
    }

    for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        core::BaseDataLinkIn::SPtr link = *it;
        DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
        data_link->update_links();
    }

    for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
        core::BaseDataLinkOut::SPtr link = *it;
        DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
        data_link->update_links();
    }

    for (auto it=node->getDataListInputs().cbegin();it!=node->getDataListInputs().cend();it++) {
        core::BaseDataListInput::SPtr link = *it;
        DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link);
        data_link->update_links();
    }

    for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
        core::BaseSignalIn::SPtr link = *it;
        SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link);
        data_link->update_links();
    }

    for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
        core::BaseSignalOut::SPtr link = *it;
        SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
        data_link->update_links();
    }
}

void NodeTaskGui::getLinks(std::vector<LinkGui*> & c) {
    auto node = m_node.lock();
    if (!node) return;

    for (auto it=node->getDataOuts().cbegin();it!=node->getDataOuts().cend();it++) {
        core::BaseDataOut::SPtr link = *it;
        DataOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataOutPin>(link);
        data_link->getLinks(c);
    }

    for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
        core::BaseDataLinkInOut::SPtr link = *it;
        DataLinkInOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link);
        data_link->getLinks(c);
    }

    for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        core::BaseDataLinkIn::SPtr link = *it;
        DataLinkInPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link);
        data_link->getLinks(c);
    }

    for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
       core::BaseDataLinkOut::SPtr link = *it;
        DataLinkOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link);
        data_link->getLinks(c);
    }

    for (auto it=node->getDataListInputs().cbegin();it!=node->getDataListInputs().cend();it++) {
        core::BaseDataListInput::SPtr link = *it;
        DataListInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link);
        data_link->getLinks(c);
    }

    for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
        core::BaseSignalIn::SPtr link = *it;
        SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link);
        data_link->getLinks(c);
    }

    for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
        core::BaseSignalOut::SPtr link = *it;
        SignalOutPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link);
        data_link->getLinks(c);
    }
}

Vec4f NodeTaskGui::getColor(NodeView * fw) {
    //     NodeActionGui * actiongui = gui.AsPointer<NodeActionGui>();
    //     if (!actiongui) return Vec4f(0,0,0,255);

    //     BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
    //     if (!nodegui) return Vec4f(0,0,0,255);

        if (!getTag().empty()) {
            auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
            auto it = node_editor->getTagColors().find(getTag());
            if (it!=node_editor->getTagColors().cend()) return it->second;
        }

    //     if (dynamic_cast<DataNodeGui*>(nodegui)) return m_data_color;
    //     else if (dynamic_cast<NodeTaskGui*>(nodegui))
    return fw->get_task_color();
    //     else if (dynamic_cast<GroupNodeGui*>(nodegui)) return m_group_color;

    // return Vec4f(0,0,0,255);
}

void NodeTaskGui::draw(NodeView * fw) {
    ContextParam & node_param = m_params[fw->getContextId()];

//    auto alpha = fw->p_alpha.getValue();
    Vec4f c = getColor(fw);

    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);

    ed::BeginNode(m_ID);


    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));
    ImVec2 posc = ImGui::GetCursorPos();
    ImGui::Dummy(ImVec2(node_param.size[0],node_param.size[1]));
    ImGui::SetCursorPos(posc);

    m_header_size[0] = drawHeader(node_param.size[0]);
    m_header_size[1] = ImGui::GetCursorPosY() - posc.y;

    ImGui::Spacing();
    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    drawPins(fw);

    if (node_param.size[0]<m_header_size[0]) node_param.size[0] = m_header_size[0];
    if (node_param.size[1]<m_header_size[1]) node_param.size[1] = m_header_size[1];

    Vec2d widget_size = Vec2d(m_header_size[0],
                              node_param.size[1] - m_header_size[1]);

    if (getWidget() && widget_size[1]>=20) {
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
        ImGui::Dummy(ImVec2(widget_size[0],widget_size[1]));
    }

    ed::EndNode();

    ImGui::PopStyleVar();
    ed::PopStyleColor();

////    m_resize.resize(d_size.getValue());
//    if (getResize()!=NULL)
//        getResize()->draw(cid,fw);
    m_resize.draw_resize(fw);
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
    // if (n->internalData().has<HideWidget>()) return;

    ContextParam & node_param = m_params[fw->getContextId()];

    Vec2d widget_size = Vec2d(m_header_size[0],
                              node_param.size[1] - m_header_size[1]);
    if (widget_size[1]<=20) return;

    //these infos should not depend on the view since they may be shared byu other node editors
    Vec2d widget_pos;
    widget_pos[0] = node_param.position[0] + 6;
    widget_pos[1] = node_param.position[1] + m_header_size[1];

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
}

// template<class T>
// inline void savePinExport(const T & it, TreeElement::SPtr e) {
//     if (it->internalData().template has<visual::ParamExportIn>()) {
//         auto child = TreeElement::create("ParamExportIn");
//         child->setAttribute("name",it->getName());
//         e->insertEndChild(child);
//     }

//     if (it->internalData().template has<ParamExportOut>()) {
//         auto child = TreeElement::create("ParamExportOut");
//         child->setAttribute("name",it->getName());
//         e->insertEndChild(child);
//     }

//     if (it->internalData().template has<LinkHideIn>()) {
//         auto child = TreeElement::create("LinkHideIn");
//         child->setAttribute("name",it->getName());
//         e->insertEndChild(child);
//     }

//     if (it->internalData().template has<LinkHideOut>()) {
//         auto child = TreeElement::create("LinkHideOut");
//         child->setAttribute("name",it->getName());
//         e->insertEndChild(child);
//     }
// }


// void NodeTaskGui::save_pin_export(TreeElement::SPtr e) {
//     auto node = getTask().lock();
//     if (! node) return;

//     for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
//         savePinExport(*it,e);
//     }

//     for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
//         savePinExport(*it,e);
//     }

//     for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
//         savePinExport(*it,e);
//     }

//     for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
//         savePinExport(*it,e);
//     }

//     for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
//         savePinExport(*it,e);
//     }

//     for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
//         savePinExport(*it,e);
//     }

//     for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
//         savePinExport(*it,e);
//     }
// }

}
