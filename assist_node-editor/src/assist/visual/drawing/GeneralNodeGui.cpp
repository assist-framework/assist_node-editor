#include "assist/core/model/Base.h"
#include "assist/core/model/BaseData.h"
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

void GeneralNodeGui::drawTreeMenu(NodeView * /*fw*/) {
    auto node = getNode();
    if (!node) return;

    TreeViewFactory::invoke(node);
}

// void GeneralNodeGui::showNodeInsights(core::BaseNode * task) {
//     std::stringstream msg;
//     msg << core::helper::NameDecoder::decodeFullClassName(task->getTypeInfo()) << std::endl;
//     msg << task->getDescription() << std::endl;


//     // auto help = task->internalData().get<visual::InternalDataHelp>();
//     // if (help) {
//     //     msg << "-----------NOTE-----------" << std::endl;
//     //     msg << help->d_help.getValue() << std::endl;
//     // }

//     ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
//     float padding = ImGui::GetTextLineHeight() ;

//     ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetMousePos() + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), ImGui::GetMousePos() + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
//                                               ImColor(122, 86, 153), padding*0.2);
//     ImGui::GetWindowDrawList()->AddText(ImGui::GetMousePos()+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );
// }

// void GeneralNodeGui::showInsight(std::chrono::system_clock::time_point & beginHooverTime,void * & hoover) {
//     core::BaseNode * node = m_node;
//     if (node == NULL) return;

//     if (node != hoover) {
//         beginHooverTime = std::chrono::system_clock::now();
//         hoover = node;
//         return;
//     }

//     if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - beginHooverTime).count() > HOVER_TIME)
//     {
//         showNodeInsights(node);
//     }
// }

const char * GeneralNodeGui::getName() {
    return m_node->getName();
}

void GeneralNodeGui::deleteNode() {
    core::BaseNode * delNode = getNode();
    auto n = delNode;
    if (!n) return;

    core::Context::getRootContext()->delNode(n);
}

core::BaseNode::SPtr GeneralNodeGui::duplicate(NodeView * fw) {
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

    BaseNodeGui * internalData = NodeEditor::toGui(res.get());
    if (internalData) {
        internalData->setPosition(fw->getContextId(),getPosition(fw->getContextId()) + Vec2d(50,0));
    }

    return res;
}

void GeneralNodeGui::resizeAction(NodeView * fw) {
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

void GeneralNodeGui::menuAction(NodeView * /*fw*/) {
    auto node = m_node;
    if (!node) return;

    if (ImGui::BeginPopup("Node Menu")) {
        ImGui::Text("%s",node->getName());
        ImGui::Separator();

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

void GeneralNodeGui::doubleClickAction(NodeView * /*fw*/) {
    visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
    if (mw) {
        mw->addPopupWidget([this]() {
            if (!core::Context::getRootContext()->getNode(m_node)) return false;
            else visual::TabViewFactory::invoke(m_node);
            return true;
        },m_node->getName());
    }
}

float GeneralNodeGui::drawHeader(float size) {
    auto node = getNode();
    if (!node) return 0.0;

    std::string taskType = node->getClassName();

    double name_size = ImGui::CalcTextSize(node->getName()).x;
    double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;

    float px = ImGui::GetCursorPosX();
    // if(auto * expandable = dynamic_cast<ExpandableNodeGui*>(m_node)) {
    //     ImGui::PushID(&expandable->is_expanded);
    //     if (expandable->isExpanded()) {
    //         if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Down)) expandable->is_expanded.setValue(false);
    //     } else {
    //         if (ImGui::ArrowButton("##OUTPUT",ImGuiDir_Right)) expandable->is_expanded.setValue(true);
    //     }
    //     ImGui::PopID();
    // }

    ImGui::SetCursorPosX(px + (size - name_size) * 0.5);

    ImGui::TextUnformatted(node->getName());

    ImGui::SetCursorPosX(px + (size - class_template_size) * 0.5);
    ImGui::TextUnformatted(taskType.c_str());

    return std::max(name_size,class_template_size);
}

void GeneralNodeGui::drawPins(NodeView * fw) {
//    ImGui::Spacing();
    ContextParam & node_param = m_params[fw->getContextId()];
    ImVec2 size(node_param.size[0] - size_padding_x(),node_param.size[1]);

    ImVec2 posc = ImGui::GetCursorPos();

    float sz_in = 0;
    float sz_out = 0;
    float sz_inout = 0;
    float sz_task = 0;

    double py = ImGui::GetCursorPosY();
    ImGui::Dummy(ImVec2(0,0));

    auto * link_container = dynamic_cast<core::BaseLinkContainer*>(m_node);
    auto * task_container = dynamic_cast<core::TaskContainer*>(m_node);
    auto * data_node = dynamic_cast<core::BaseDataNode*>(m_node);
    auto * block_node = dynamic_cast<core::BlockNode*>(m_node);

    ///INOUT
    if(link_container && fw->show_data_links()) {
        for (auto link : link_container->getLinks()) {
            if(!dynamic_cast<core::BaseDataLinkInOut*>(link)) continue;

            auto data_link = NodeEditor::toPinGui(link);
            if(!data_link) continue;
            
            sz_inout = std::max(sz_inout, data_link->draw(fw,size.x));
        }
    }
    if(data_node) {
        auto pin_data_connection = NodeEditor::toPinGui(data_node);
        if (! pin_data_connection) return;
        sz_inout = std::max(sz_inout, pin_data_connection->draw(fw,size.x));
    }

    ///INPUT
    double pos_y = ImGui::GetCursorPosY();
    ImGui::Dummy(ImVec2(0,0));

    if (link_container && fw->show_data_links()) {
        for (auto link : link_container->getLinks()) {
            if(!dynamic_cast<core::BaseDataListInput*>(link)
            && !dynamic_cast<core::BaseDataLinkIn*>(link)) continue;

            auto data_link = NodeEditor::toPinGui(link);
            if(!data_link) continue;
            
            sz_in = std::max(sz_in, data_link->draw(fw, size.x));
        }
    }
    if(block_node) {
        for(core::BlockNode::BlockInput * input : block_node->getInputs()) {
            auto gui = NodeEditor::toPinGui<BlockInputPin>(input);
            if(!gui) continue;

            gui->draw(fw, size.x);
            ImGui::SameLine(0);

            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (PIN_ICON_SIZE - ImGui::CalcTextSize(input->getName()).y)/2);
            ImGui::Text("%s", input->getName());

            sz_in = std::max(sz_in, PIN_ICON_SIZE + ImGui::CalcTextSize(input->getName()).x + 30);
        }
    }

    double pos_y_in = ImGui::GetCursorPosY();
    ImGui::SetCursorPosY(pos_y);
    ImGui::Dummy(ImVec2(0,0));

    ///OUTPUT
    if (link_container && fw->show_data_links()) {
        for (auto it=link_container->getDataOuts().cbegin();it!=link_container->getDataOuts().cend();it++) {
            core::BaseDataOut * link = *it;

            auto data_link = NodeEditor::toPinGui(link);
            if(!data_link) continue;

            sz_out = std::max(sz_out, data_link->draw(fw,size.x));
        }

        for (auto it=link_container->getLinks().cbegin();it!=link_container->getLinks().cend();it++) {
            core::BaseLink * link = *it;
            if(!dynamic_cast<core::BaseDataLinkOut*>(link)) continue;

            auto data_link = NodeEditor::toPinGui(link);
            if(!data_link) continue;
            
            sz_out = std::max(sz_out, data_link->draw(fw,size.x));
        }
    }
    if(block_node) {
        for(core::BlockNode::BlockOutput * output : block_node->getOutputs()) {
            auto gui = NodeEditor::toPinGui<BlockOutputPin>(output);
            if(!gui) continue;

            float px = ImGui::GetCursorPosX();
            float py = ImGui::GetCursorPosY();
            float width = PIN_ICON_SIZE + ImGui::CalcTextSize(output->getName()).x + 30;

            ImGui::SetCursorPosX(px + node_param.size[0] - width);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (PIN_ICON_SIZE - ImGui::CalcTextSize(output->getName()).y)/2);
            ImGui::Text("%s", output->getName());
            ImGui::SameLine(0);
            ImGui::SetCursorPosY(py);
            gui->draw(fw, size.x);

            sz_out = std::max(sz_out, width);
        }
    }

    double pos_y_out = ImGui::GetCursorPosY();

    ImGui::SetCursorPosY(std::max(pos_y_in,pos_y_out));
    ImGui::Dummy(ImVec2(0,0));

    ///TASKS
    if(task_container && fw->show_tasks() && task_container->getTasks().size()) {
        ImGui::SetCursorPosX(posc.x);
        ImGui::Dummy(ImVec2(0,0));

        for(core::BaseLocalTask* task : task_container->getTasks()) {
            auto task_link = NodeEditor::toPinGui(task);
            if(!task_link) continue;

            sz_task = std::max(sz_task, task_link->draw(fw,size.x));
        }
    }

    double sizeX = std::max(std::max(sz_in + sz_out + 100, sz_inout), sz_task);
    double sizeY = ImGui::GetCursorPosY() - py;

    m_header_size[0] = std::max(m_header_size[0],sizeX);
    m_header_size[1] += sizeY + size_padding_y();
}

void GeneralNodeGui::get_links(std::vector<LinkGui*> & /*links*/) {
    auto node = m_node;
    if (!node) return;
}

Vec4f GeneralNodeGui::getColor(NodeView * fw) {
    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) return it->second;
    }

    return fw->get_task_color();
}

void GeneralNodeGui::draw(NodeView * fw) {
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

    if (ImGui::IsItemHovered()) {
        ImGui::SetNextWindowPos(ImGui::GetMousePos() + ImVec2(16,16));
        ImGui::BeginTooltip();
            ImGui::Text("Class: %s",core::helper::NameDecoder::decodeClassName(m_node->getTypeInfo()).c_str());
            ImGui::Text("Template: %s",core::helper::NameDecoder::decodeTemplateName(m_node->getTypeInfo()).c_str());
            ImGui::Text("Namespace: %s",core::helper::NameDecoder::decodeNamespaceName(m_node->getTypeInfo()).c_str());
        ImGui::EndTooltip();
    }

    m_resize.draw_resize(fw->get_resizePadding());
}

void GeneralNodeGui::renderWidget(int tabs_y, NodeView * fw) {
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


void GeneralNodeGui::dragAction(NodeView * fw) {
    auto pos = ed::GetNodePosition(getId());
    setPosition(fw->getContextId(),pos.x,pos.y);
}

}
