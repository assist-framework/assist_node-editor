#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/WidgetNodeConfig.h>


namespace assist::visual {

void DataNodeGui::drawTreeMenu(NodeView * fw) {

}


void DataNodeGui::showDataNodeInsights(core::BaseNode * node) {
    std::stringstream msg;
    msg << core::helper::NameDecoder::decodeFullClassName(node->getTypeInfo()) << std::endl;

    auto help = node->internalData().get_from_xml<core::InternalDataHelp>();
    if (help) {
        msg << "-----------NOTE-----------" << std::endl;
        msg << help->d_help.getValue() << std::endl;
    }

    msg << "****************************" << std::endl;

    ImVec2 initCursor = ImGui::GetCursorPos();
    ImGui::SetCursorPos(ImGui::GetMousePos());
    ImVec2 currCursor = ImGui::GetCursorPos();
    ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
    float padding = ImGui::GetTextLineHeight() ;

    ImGui::GetWindowDrawList()->AddRectFilled(currCursor + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), currCursor + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                              ImColor(122, 86, 153), padding*0.2);
    ImGui::GetWindowDrawList()->AddText(currCursor+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );

    ImGui::SetCursorPos(initCursor);
}

void DataNodeGui::showInsight(std::chrono::system_clock::time_point & beginHooverTime,void * & hoover) {
    auto n = getNode().lock();
    if (n == NULL) return;

    if (n.get() != hoover) {
        beginHooverTime = std::chrono::system_clock::now();
        hoover = n.get();
        return;
    }

    if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - beginHooverTime).count() > HOVER_TIME)
    {
        showDataNodeInsights(n.get());
    }
}

const std::string & DataNodeGui::getName() {
    core::BaseNode::WPtr delNode = getNode();
    auto n = delNode.lock();
    if (!n) return "???";
    return n->getName();
}

void DataNodeGui::deleteNode() {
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

core::BaseNode::SPtr DataNodeGui::duplicate(NodeView * fw) {
    auto n = getNode().lock();
    if (!n) return NULL;

    core::BaseObjectDescription currObject;
    currObject.className = n->getClassName();
    currObject.templateName = n->getTemplateName();

    auto res = core::Context::getRootContext()->createNode(&currObject);
    if (res) {
        //copy params
        for(auto param : n->getParams()) {
            if (param->getName()!=std::string("name"))
                res->setAttribute(param->getName(),param->getValueString());
        }

        BaseNodeGui::SPtr internalData = NodeGuiFactory::create(res);
        if (internalData) {
            internalData->setPosition(fw->getContextId(),getPosition(fw->getContextId()) + Vec2d(50,0));
            internalData->resize(fw->getContextId(),getSize(fw->getContextId())[0],getSize(fw->getContextId())[1]);
        }
    }

    return res;
}

void DataNodeGui::resizeAction(NodeView * fw) {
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


void DataNodeGui::menuAction(NodeView * /*fw*/) {
    if (ImGui::BeginPopup("Node Menu")) {
        ImGui::Text("%s",m_data.lock()->getName().c_str());
        ImGui::Separator();

        ActionMenuFactory::draw_as_tree((core::BaseNode::WPtr) m_data);

        ImGui::EndPopup();
    }
}

void DataNodeGui::doubleClickAction(NodeView * /*fw*/) {
//    auto w = WidgetFactory::getFactory()->create(m_data);
//    if (w) {
//        auto backend = core::Context::getRootContext()->internalData().get_or_create<visual::Backend>();
//        auto window = backend->getActiveWindow();
//        if (window) window->addPopupWidget(w);
//    }
    auto backend = core::Context::getRootContext()->internalData().get_or_create<visual::Backend>();
    BaseWidget::SPtr widget(new WidgetNodeConfig(getNode()));
    backend->getActiveWindow()->addPopupWidget(widget,getData().lock()->getName());
}

Vec4f DataNodeGui::getColor(NodeView * fw) {
    if (getId() == fw->getGroupingGroup()) return Vec4f(0,255,0,255);

    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) return it->second;
    }

    return fw->get_data_color();
}

void DataNodeGui::draw(NodeView * fw) {
    const std::string & cid = fw->getContextId();

    ContextParam & node_param = m_params[cid];

//    auto alpha = fw->p_alpha.getValue();
    Vec4f c = getColor(fw);

//    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));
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

    double widget_width = node_param.size[0] - 20;
    double widget_height = node_param.size[1] - minimumSize.y - 12;
    ImGui::Dummy(ImVec2(widget_width,widget_height));

    ed::EndNode();

    ImGui::PopStyleVar();
    ed::PopStyleColor();

////    m_resize.resize(d_size.getValue());
//    if (getResize()!=NULL)
//        getResize()->draw(cid,fw);
    draw_resize(fw);
}

void DataNodeGui::drawHeader(NodeView * fw) {
    auto data = m_data.lock();
    if (!data) return;


    std::string fullName = data->getClassName();    
    if (data->getTemplateName().size()) fullName += "<" + data->getTemplateName() + ">";
    std::string short_template_name = data->getClassName() + std::string("<...>");

    double name_size = ImGui::CalcTextSize(data->getName().c_str()).x;
    double class_template_size = ImGui::CalcTextSize(fullName.c_str()).x;
    double short_template_size = ImGui::CalcTextSize(short_template_name.c_str()).x;

    ContextParam & node_param = m_params[fw->getContextId()];
    ImVec2 posc(node_param.cursor_position[0],node_param.cursor_position[1]);

    ImGui::SetCursorPos(ImVec2(posc.x + node_param.size[0] * 0.5 - name_size * 0.5, posc.y));

    bool save = data->hasFlag(core::BaseConnectable::NO_SAVE);
    ImColor color;
    if (save) {
        if (data->hasFlag(core::BaseConnectable::SAVE_XML)) color = ImColor(255,255,0,255);
        else color = ImColor(255,0,0,255);
    } else color = ImColor(0,255,0,255);

    ImGui::TextColored(color,"%s",data->getName().c_str());

    //text
    if (node_param.size[0]>=(class_template_size + 20)) {
        ImGui::SetCursorPos(ImVec2(posc.x+ node_param.size[0] * 0.5 - class_template_size * 0.5,posc.y + 15));
        ImGui::TextColored(color,"%s",fullName.c_str());
    } else if(node_param.size[0]>=(short_template_size + 20)) {
        ImGui::SetCursorPos(ImVec2(posc.x + node_param.size[0] * 0.5 - short_template_size * 0.5, posc.y + 15));
        ImGui::TextColored(color,"%s",(data->getClassName() + std::string("<...>")).c_str());
    } else {
        ImGui::SetCursorPos(ImVec2(posc.x+ node_param.size[0] * 0.5 - 10, posc.y + 15));
        ImGui::TextColored(color,"%s",std::string("...").c_str());
    }

    if (m_export.size()) {
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
        ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    node_param.header_size = Vec2d(name_size,
                                   ImGui::GetCursorPos().y - node_param.cursor_position[1]);
}

void DataNodeGui::drawPins(NodeView * fw) {
    auto data = m_data.lock();
    if (!data) return;

    //pins
    ContextParam & node_param = m_params[fw->getContextId()];
    ImVec2 size(node_param.size[0],node_param.size[1]);

    bool valid = data->isValid();
    int valid_alpha = 255;//(valid) ? VALID_ALPHA*2 : INVALID_ALPHA*2;//why do we need to multi by 2 ?

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                               node_param.cursor_position[1]));

    auto pin_data_connection = data->internalData().get_or_create<NodePinGui,DataNodePin>(this);

    if (pin_data_connection) pin_data_connection->draw_in(fw,valid,valid_alpha);

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0] + node_param.size[0] - 25,
                               node_param.cursor_position[1]));

    if (pin_data_connection) pin_data_connection->draw_out(fw,valid,valid_alpha);

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                               node_param.cursor_position[1] + node_param.header_size[1]));

    float sz_in = 0;
    double pos_y_in = ImGui::GetCursorPosY();
    for (auto it = data->getParams().cbegin(); it != data->getParams().cend(); it++) {
        core::BaseParameter::SPtr param = *it;
        if (is_hidden(param.get())) continue;

        ParamInPin::SPtr data_link = param->internalData().get_or_create<ParamInPin, ParamInPin>(param,this);
        float calc = data_link->draw(fw, 0);
        sz_in = std::max(sz_in, calc);
    }

    float sz_out = 0;
    ImGui::SetCursorPosY(pos_y_in);
    for (auto it = data->getParams().cbegin(); it != data->getParams().cend(); it++) {
        core::BaseParameter::SPtr param = *it;
        if (is_hidden(param.get())) continue;

        ParamOutPin::SPtr data_link = param->internalData().get_or_create<ParamOutPin, ParamOutPin>(param,this);
        float calc = data_link->draw(fw, size.x);
        sz_out = std::max(sz_out, calc);
    }

    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
    ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    node_param.pin_size = Vec2d(60,
                                ImGui::GetCursorPos().y - node_param.header_size[1] - node_param.cursor_position[1]);
}

void DataNodeGui::dragAction(NodeView * fw) {
    auto pos = ed::GetNodePosition(getId());
    setPosition(fw->getContextId(),pos.x,pos.y);

    ImGuiIO& io = ImGui::GetIO();
    if (io.MouseReleased[ImGuiMouseButton_Left]) fw->do_group_or_ungroup(getId());
    else fw->try_group_or_ungroup(getId());
}

void DataNodeGui::draw_resize(NodeView * fw) {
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

BaseWidget::SPtr DataNodeGui::getWidget() {
    auto data = m_data.lock();
    if (!data) return NULL;

    BaseWidget::SPtr widget = data->internalData().get<BaseWidget>();
    if (widget==NULL) {
        widget = WidgetFactory::getFactory()->create(data);
        if (widget == NULL) return NULL;
        data->internalData().set<BaseWidget>(widget);
    }
    return widget;
}

void DataNodeGui::getLinks(std::vector<LinkGui*> & c) {
    auto node = m_data.lock();
    if (!node) return;

    auto pin_data_connection = node->internalData().get_or_create<NodePinGui,DataNodePin>(this);
    pin_data_connection->getLinks(c);

    for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
        core::BaseParameter::SPtr param = *it;
        ParamInPin::SPtr pin_in = param->internalData().get_or_create<ParamInPin,ParamInPin>(param,this);
        pin_in->getLinks(c);

        ParamOutPin::SPtr pin_out = param->internalData().get_or_create<ParamOutPin,ParamOutPin>(param,this);
        pin_out->getLinks(c);
    }
}


void DataNodeGui::update_links() {
    auto node = m_data.lock();
    if (!node) return;

    auto pin_data_connection = node->internalData().get_or_create<NodePinGui,DataNodePin>(this);
    pin_data_connection->update_links();

    for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
        core::BaseParameter::SPtr param = *it;
        ParamInPin::SPtr pin_in = param->internalData().get_or_create<ParamInPin,ParamInPin>(param,this);
        pin_in->update_links();

        ParamOutPin::SPtr pin_out = param->internalData().get_or_create<ParamOutPin,ParamOutPin>(param,this);
        pin_out->update_links();
    }
}

void DataNodeGui::renderWidget(int tabs_y, NodeView * fw) {
    auto n = getNode().lock();
    if (n == NULL) return;
    if (n->internalData().has<HideWidget>()) return;

    ContextParam & node_param = m_params[fw->getContextId()];

    //these infos should not depend on the view since they may be shared byu other node editors
    Vec2d widget_pos;
    widget_pos[0] = node_param.position[0] + 6;
    widget_pos[1] = node_param.position[1] + node_param.header_size[1] + node_param.pin_size[1] + 16;

    Vec2d widget_size;
    widget_size[0] = node_param.size[0] + 6;
    widget_size[1] = node_param.size[1] - node_param.header_size[1] - node_param.pin_size[1];

    if (widget_size[1]<=20) return;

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

}
