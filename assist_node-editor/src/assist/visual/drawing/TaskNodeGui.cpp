#include "assist/core/model/Base.h"
#include "assist/core/model/BaseData.h"
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/internaldata/InternalDataHelp.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

void NodeTaskGui::drawTreeMenu(NodeView * /*fw*/) {
    auto node = getTask();
    if (!node) return;

    TreeViewFactory::draw(node);
//    if (ImGui::BeginPopup("Node Menu")) {
//        ImGui::Text("%s",node->getName());
//        ImGui::Separator();

//        if (ImGui::TreeNode("Params")) {
////             for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
//            //     ImGui::Checkbox()
//            // }
//            ImGui::TreePop();

//            // for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
//            //     savePinExport(*it,e);
//            // }

//            // for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
//            //     savePinExport(*it,e);
//            // }

//            // for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
//            //     savePinExport(*it,e);
//            // }

//            // for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
//            //     savePinExport(*it,e);
//            // }

//            // for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
//            //     savePinExport(*it,e);
//            // }

//            // for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
//            //     savePinExport(*it,e);
//            // }
//        }

//        ImGui::EndPopup();
//    }

}

void NodeTaskGui::showTaskNodeInsights(core::TaskNode * task) {
    std::stringstream msg;
    msg << core::helper::NameDecoder::decodeFullClassName(task->getTypeInfo()) << std::endl;
    msg << task->getDescription() << std::endl;


    auto help = task->internalData().get<visual::InternalDataHelp>();
    if (help) {
        msg << "-----------NOTE-----------" << std::endl;
        msg << help->d_help.getValue() << std::endl;
    }

    ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
    float padding = ImGui::GetTextLineHeight() ;

    ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetMousePos() + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), ImGui::GetMousePos() + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                              ImColor(122, 86, 153), padding*0.2);
    ImGui::GetWindowDrawList()->AddText(ImGui::GetMousePos()+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );
}

void NodeTaskGui::showLocalTaskInsights(core::BaseLocalTask* task) {
    std::stringstream msg;
    msg << core::helper::NameDecoder::decodeFullClassName(task->getTypeInfo()) << " n_exec=" << task->getNbExec() <<  std::endl;
    msg << task->getHelp() << std::endl;

    if (auto c = dynamic_cast<core::SignalContainer*>(task)) {
        fill_signal_message(msg,c);
    }

    msg << "Requirements:" << std::endl;
    const auto & req = task->getPolicy()->get_requirements();
    for (unsigned i=0;i<req.size();i++) {
        msg << " -" << core::helper::NameDecoder::decodeFullClassName(req[i]->typeInfo()) << ": " << req[i]->toString() << std::endl;
    }

    msg << "Inputs:" << std::endl;
    const auto & inputs = task->getPolicy()->get_inputs();
    for (unsigned i=0;i<inputs.size();i++) {
        msg << " -" << core::helper::NameDecoder::decodeFullClassName(inputs[i]->typeInfo()) << ": " <<inputs[i]->toString() << std::endl;
    }

    ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
    float padding = ImGui::GetTextLineHeight() ;

    ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetMousePos() + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), ImGui::GetMousePos() + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                              ImColor(122, 86, 153), padding*0.2);
    ImGui::GetWindowDrawList()->AddText(ImGui::GetMousePos()+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );
}

void NodeTaskGui::showInsight(std::chrono::system_clock::time_point & beginHooverTime,void * & hoover) {
    core::TaskNode * node = m_node;
    if (node == NULL) return;

    for(unsigned t=0;t<node->getTasks().size();t++) {
        core::BaseLocalTask* task = node->getTasks()[t];
        
        DataTaskPinGui * task_link = dynamic_cast<DataTaskPinGui*>(NodeEditor::toGui(task).get());
        if(!task_link) continue;

        if (task_link->isHoovered()) {
            if (task != hoover) {
                beginHooverTime = std::chrono::system_clock::now();
                hoover = task;
                return;
            }

            if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - beginHooverTime).count() > HOVER_TIME) {
                showLocalTaskInsights(task);
            }

            return;
        }
    }

    if (node != hoover) {
        beginHooverTime = std::chrono::system_clock::now();
        hoover = node;
        return;
    }

    if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - beginHooverTime).count() > HOVER_TIME)
    {
        showTaskNodeInsights(node);
    }
}

const char * NodeTaskGui::getName() {
    core::BaseNode * delNode = getNode();
    auto n = delNode;
    if (!n) return "???";
    return n->getName();
}

void NodeTaskGui::deleteNode() {
    core::BaseNode * delNode = getNode();
    auto n = delNode;
    if (!n) return;

    core::Context::getRootContext()->delNode(n);

    // core::helper::Scheduler::executeLater([delNode](){
    //     auto n = delNode.lock();
    //     if (!n) return;

    //     core::Context::getRootContext()->delNode(n);
    // });
}

core::BaseNode::SPtr NodeTaskGui::duplicate(NodeView * fw) {
    auto n = getNode();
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

    BaseNodeGui::SPtr internalData = NodeGuiFactory::create(res.get());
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
    auto node = m_node;
    if (!node) return;

    if (ImGui::BeginPopup("Node Menu")) {
        ImGui::Text("%s",node->getName());
        ImGui::Separator();

        std::vector<core::BaseConnectable*> connectable;
        connectable.insert(connectable.end(), node->getInOutputLinks().begin(), node->getInOutputLinks().end());
        connectable.insert(connectable.end(), node->getOutputLinks().begin(), node->getOutputLinks().end());
        connectable.insert(connectable.end(), node->getInputLinks().begin(), node->getInputLinks().end());
        connectable.insert(connectable.end(), node->getDataListInputs().begin(), node->getDataListInputs().end());
        connectable.insert(connectable.end(), node->getDataOuts().begin(), node->getDataOuts().end());
        connectable.insert(connectable.end(), node->getOutputSignals().begin(), node->getOutputSignals().end());
        

        if(ImGui::TreeNode("Pins")) {
            for(core::BaseConnectable * link : connectable) {
                auto pin = NodeEditor::toGui(link);

                if(pin->visibility == NodePinGui::Visibility::force)
                    ImGui::BeginDisabled();
                ImGui::Checkbox(link->getName(), (bool*)&pin->visibility); // harmless little hack
                if(pin->visibility == NodePinGui::Visibility::force) {
                    ImGui::EndDisabled();
                }
            }

            for(core::BaseLocalTask * task : node->getTasks()) {
                auto taskpin = std::dynamic_pointer_cast<DataTaskPinGui>(NodeEditor::toGui(task));
                if(!taskpin) continue; // shouldn't happen

                auto const& pins = taskpin->getSignalPins();
                if(pins.size() == 0) continue;

                if(ImGui::TreeNode(task->getName())) {
                    // this is not pretty, but pins and inputs are stored in the same order
                    // toGui should be applied on inputs to directly retrive the corerct pin
                    // but this requires an in depth modification of existing code (mainly factory) which is keep for later
                    auto const& inputs = task->getPolicy()->get_inputs();
                    
                    int input_offset = 0;
                    for(size_t i = 0; i < pins.size(); ++i) {
                        // inputs which does not display have to be skip to keep indexing correct
                        while(!dynamic_cast<core::TaskInput_OnBaseSignal*>(inputs[i + input_offset]))
                            ++input_offset;

                        if(pins[i]->visibility == NodePinGui::Visibility::force)
                            ImGui::BeginDisabled();

                        // ensure poor user naming doesn't cause issue with imgui IDs
                        std::string name(inputs[i]->getName());
                        name += "##" + std::to_string(i);

                        ImGui::Checkbox(name.c_str(), (bool*)&pins[i]->visibility); // harmless little hack
                        if(pins[i]->visibility == NodePinGui::Visibility::force) {
                            ImGui::EndDisabled();
                        }
                    }
                    ImGui::TreePop();
                }
            }
            ImGui::TreePop();
        }

        // if (ImGui::TreeNode("Params")) {
        //     // for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
        //     //     ImGui::Checkbox()
        //     // }
        //     // ActionMenuFactory::draw_as_tree(m_node.lock());
        //     ImGui::TreePop();
        // }



        ImGui::EndPopup();
    }
    // visual::ActionMenuFactory::draw(m_node);
}

void NodeTaskGui::doubleClickAction(NodeView * /*fw*/) {
    visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
    if (mw) {
        mw->addPopupWidget([this]() {
            if (!core::Context::getRootContext()->getNode(m_node)) return false;
            else visual::TabViewFactory::draw(m_node);
            return true;
        },m_node->getName());
    }
}

float NodeTaskGui::drawHeader(float size) {
    auto node = m_node;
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
    auto node = m_node;
    if (!node) return;

//    ImGui::Spacing();
    ContextParam & node_param = m_params[fw->getContextId()];
    ImVec2 size(node_param.size[0] - size_padding_x(),node_param.size[1]);

    ImVec2 posc = ImGui::GetCursorPos();

    float sz_in = 0;
    float sz_out = 0;
    float sz_inout = 0;
    float sz_task = 0;

    double py = ImGui::GetCursorPosY();

    ///INOUT
    if (fw->show_data_links()) {
        for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
            core::BaseDataLinkInOut * link = *it;
            if (! is_hidden(link)) continue;

            NodePinGui::SPtr data_link = NodeEditor::toGui(link);
            if(!data_link) continue;
            float calc = data_link->draw(fw,size.x);
            sz_inout = std::max(sz_inout,calc);
        }
    }

    ///INPUT
    double pos_y = ImGui::GetCursorPosY();
    ImGui::Dummy(ImVec2(0,0));
    // if (fw->show_signals()) {
    //     for (auto it = node->getInputSignals().cbegin(); it != node->getInputSignals().cend(); it++) {
    //         core::BaseSignalIn * link = *it;
    //         if (! is_hidden(link)) continue;

    //         NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link);
    //         float calc = data_link->draw(fw, size.x);
    //         sz_in = std::max(sz_in, calc);
    //     }
    // }

    if (fw->show_data_links()) {
        for (auto it = node->getDataListInputs().cbegin(); it != node->getDataListInputs().cend(); it++) {
            core::BaseDataListInput * link = *it;
            if (! is_hidden(link)) continue;

            // NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, DataListInputPin>(link);
            NodePinGui::SPtr data_link = NodeEditor::toGui(link);
            if(!data_link) continue;
            float calc = data_link->draw(fw, size.x);
            sz_in = std::max(sz_in, calc);
        }

        for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
            core::BaseDataLinkIn * link = *it;
            if (! is_hidden(link)) continue;

            NodePinGui::SPtr data_link = NodeEditor::toGui(link);
            if(!data_link) continue;
            float calc = data_link->draw(fw,size.x);
            sz_in = std::max(sz_in,calc);
        }
    }
    double pos_y_in = ImGui::GetCursorPosY();
    ImGui::SetCursorPosY(pos_y);
    ImGui::Dummy(ImVec2(0,0));

    ///OUTPUT
    if (fw->show_signals()) {
        for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
            core::BaseSignalOut * link = *it;
            if (! is_hidden(link)) continue;

            NodePinGui::SPtr data_link = NodeEditor::toGui(link);
            if(!data_link) continue;
            float calc = data_link->draw(fw,size.x);
            sz_out = std::max(sz_out,calc);
        }
    }

    if (fw->show_data_links()) {
        for (auto it=node->getDataOuts().cbegin();it!=node->getDataOuts().cend();it++) {
            core::BaseDataOut * link = *it;
            if (! is_hidden(link)) continue;

            NodePinGui::SPtr data_link = NodeEditor::toGui(link);
            if(!data_link) continue;
            float calc = data_link->draw(fw,size.x);
            sz_out = std::max(sz_out,calc);
        }

        for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
            core::BaseDataLinkOut * link = *it;
            if (! is_hidden(link)) continue;

            NodePinGui::SPtr data_link = NodeEditor::toGui(link);
            if(!data_link) continue;
            float calc = data_link->draw(fw,size.x);
            sz_out = std::max(sz_out,calc);
        }
    }

    double pos_y_out = ImGui::GetCursorPosY();

    ImGui::SetCursorPosY(std::max(pos_y_in,pos_y_out));
    ImGui::Dummy(ImVec2(0,0));

    if (fw->show_tasks() && node->getTasks().size()) {
        ImGui::SetCursorPosX(posc.x);
        ImGui::Dummy(ImVec2(0,0));

        for(unsigned t=0;t<node->getTasks().size();t++) {
            core::BaseLocalTask* task = node->getTasks()[t];
            
            NodePinGui::SPtr task_link = NodeEditor::toGui(task);
            if(!task_link) continue;
            float calc = task_link->draw(fw,size.x);
            sz_task = std::max(sz_task,calc);
        }
    }

    double sizeX = std::max(sz_in + sz_out, sz_inout) + 100;
    double sizeY = ImGui::GetCursorPosY() - py;

    m_header_size[0] = std::max(m_header_size[0],sizeX);
    m_header_size[1] += sizeY + size_padding_y();
}

void NodeTaskGui::get_links(std::vector<LinkGui*> & links) {
    auto node = m_node;
    if (!node) return;

    for (auto it=node->getDataOuts().cbegin();it!=node->getDataOuts().cend();it++) {
        core::BaseDataOut * link = *it;
        
        NodePinGui::SPtr data_link = NodeEditor::toGui(link);
        if(!data_link) continue;
        data_link->get_links(links);
    }

    for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
        core::BaseDataLinkInOut * link = *it;
        NodePinGui::SPtr data_link = NodeEditor::toGui(link);
        if(!data_link) continue;
        
        data_link->get_links(links);
    }

    for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        core::BaseDataLinkIn * link = *it;
        NodePinGui::SPtr data_link = NodeEditor::toGui(link);
        if(!data_link) continue;
        
        data_link->get_links(links);
    }

    for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
        core::BaseDataLinkOut * link = *it;
        NodePinGui::SPtr data_link = NodeEditor::toGui(link);
        if(!data_link) continue;
        
        data_link->get_links(links);
    }

    for (auto it=node->getDataListInputs().cbegin();it!=node->getDataListInputs().cend();it++) {
        core::BaseDataListInput * link = *it;
        NodePinGui::SPtr data_link = NodeEditor::toGui(link);
        if(!data_link) continue;
        
        data_link->get_links(links);
    }

    // for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
    //     core::BaseSignalIn * link = *it;
    //     SignalInputPin::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link);
    //     data_link->update_links();
    // }

    for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
        core::BaseSignalOut * link = *it;
        NodePinGui::SPtr data_link = NodeEditor::toGui(link);
        if(!data_link) continue;
        
        data_link->get_links(links);
    }


    for (auto it=node->getTasks().cbegin();it!=node->getTasks().cend();it++) {
        auto * link = *it;
        NodePinGui::SPtr data_link = NodeEditor::toGui(link);
        if(!data_link) continue;
        
        data_link->get_links(links);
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

    ImGui::Dummy(ImVec2(node_param.size[0]-size_padding_x(),
                        node_param.size[1]-size_padding_y()));

    ImGui::SetCursorPos(posc);

    m_header_size[0] = drawHeader(node_param.size[0]-size_padding_x()) + size_padding_x();
    m_header_size[1] = ImGui::GetCursorPosY() - posc.y;

    ImGui::Spacing();
    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0]-size_padding_x(), 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    drawPins(fw);

    if (node_param.size[0]<m_header_size[0]) node_param.size[0] = m_header_size[0];
    if (node_param.size[1]<m_header_size[1]) node_param.size[1] = m_header_size[1];

    double widget_size = node_param.size[1]-m_header_size[1];

    if (widget_size>20) {
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0]-size_padding_x(), 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    ed::EndNode();

    ImGui::PopStyleVar();
    ed::PopStyleColor();

////    m_resize.resize(d_size.getValue());
//    if (getResize()!=NULL)
//        getResize()->draw(cid,fw);

    float RESIZE_PADDING = fw->get_resizePadding();
    auto size_resize = getSize(fw->getContextId()) + Vec2d(RESIZE_PADDING,RESIZE_PADDING)*2;
    auto position = getPosition(fw->getContextId()) - Vec2d(RESIZE_PADDING,RESIZE_PADDING);
    m_resize.draw_resize(position,size_resize);
}

void NodeTaskGui::renderWidget(int tabs_y, NodeView * fw) {
    auto n = m_node;
    if (n == NULL) return;
    // if (n->internalData().has<HideWidget>()) return;

    ContextParam & node_param = m_params[fw->getContextId()];

    Vec2d widget_size = Vec2d(node_param.size[0] - 12,
                              node_param.size[1] - m_header_size[1] - 12);
    if (widget_size[1]<=20) return;

    //these infos should not depend on the view since they may be shared byu other node editors
    Vec2d widget_pos;
    widget_pos[0] = node_param.position[0] + 6;
    widget_pos[1] = node_param.position[1] + m_header_size[1] + 6;

    auto view_rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
    if (! view_rect.Overlaps(ImRect(widget_pos[0],
                                    widget_pos[1],
                                    widget_pos[0]+widget_size[0],
                                    widget_pos[1]+widget_size[1]))) return;

    auto widget = visual::get_widget(n);
    if (widget==NULL) return;

    double pos_x = (widget_pos[0] - view_rect.Min.x)/ed::GetCurrentZoom();
//    double pos_y = ed::CanvasToScreen(ImVec2(m_widget_pos_x,m_widget_pos_y)).y - screen_y;
    double pos_y = (widget_pos[1] - view_rect.Min.y)/ed::GetCurrentZoom() + tabs_y;
    double width = widget_size[0]/ed::GetCurrentZoom();
    double height = widget_size[1]/ed::GetCurrentZoom();

    ImGui::SetCursorPos(ImVec2(pos_x,pos_y));

    ImGuiID id((long) widget.get());
    ImGui::BeginChild(id, ImVec2(width,height));
        ImGui::SetWindowFontScale(1/ed::GetCurrentZoom());
        widget->draw();
        ImGui::SetWindowFontScale(1);
    ImGui::EndChild();
}


void NodeTaskGui::dragAction(NodeView * fw) {
    auto pos = ed::GetNodePosition(getId());
    setPosition(fw->getContextId(),pos.x,pos.y);
}

}
