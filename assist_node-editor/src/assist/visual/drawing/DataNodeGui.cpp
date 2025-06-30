#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/internaldata/InternalDataHelp.h>
#include <assist/visual/Utils.h>
#include <assist/visual/VisualFactory.h>

namespace assist::visual {

void DataNodeGui::drawTreeMenu(NodeView * /*fw*/) {
    auto data = m_data.lock();
    if (!data) return;

    TreeViewFactory::draw(data);
}


void DataNodeGui::showDataNodeInsights(core::BaseNode * node) {
    std::stringstream msg;
    msg << core::helper::NameDecoder::decodeFullClassName(node->getTypeInfo()) << std::endl;

    auto help = node->internalData().get_or_create<visual::InternalDataHelp>();
    if (help) {
        msg << "-----------NOTE-----------" << std::endl;
        msg << help->d_help.getValue() << std::endl;
    }

    msg << "****************************" << std::endl;

    ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
    float padding = ImGui::GetTextLineHeight() ;

    ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetMousePos() + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), ImGui::GetMousePos() + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                              ImColor(122, 86, 153), padding*0.2);
    ImGui::GetWindowDrawList()->AddText(ImGui::GetMousePos()+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );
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

const char * DataNodeGui::getName() {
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

    auto res = core::ObjectFactory::create(&currObject);
    if (res) {
        //copy params
        for(auto param : n->getParams()) {
            if (param->getName()!=std::string("name"))
                res->setParam(param->getName(),param->getValueString());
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


void DataNodeGui::menuAction(NodeView * /*fw*/) {
    if (ImGui::BeginPopup("Node Menu")) {
        ImGui::Text("%s",m_data.lock()->getName());
        ImGui::Separator();

        ImGui::Checkbox("Show Widget",&m_show_widget);

        auto w = get_widget(m_data.lock());
        w->draw_widget(0,0);
        ImGui::SameLine();
        ImGui::Text("Value");

        // ActionMenuFactory::draw_as_tree((core::BaseNode::WPtr) m_data);

        ImGui::EndPopup();
    }
}

void DataNodeGui::doubleClickAction(NodeView * /*fw*/) {
    // auto backend = core::Context::getRootContext()->internalData().get_or_create<visual::Backend>();
    // BaseWidget::SPtr widget(new WidgetNodeConfig(getNode()));
    // backend->getActiveWindow()->addPopupWidget(widget,getData().lock()->getName());
}

Vec4f DataNodeGui::getColor(NodeView * fw) {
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
    ImGui::Dummy(ImVec2(node_param.size[0],node_param.size[1]));

    ImGui::SetCursorPos(posc);
    m_header_size[0] = drawHeader(node_param.size[0]);
    m_header_size[1] = ImGui::GetCursorPos().y - posc.y;

    ImGui::SetCursorPos(posc);
    drawPins(fw,node_param.size[0]);

    if (node_param.size[0]<m_header_size[0]) node_param.size[0] = m_header_size[0];
    if (node_param.size[1]<m_header_size[1]) node_param.size[1] = m_header_size[1];

    double widget_width = node_param.size[0] - 20;
    double widget_height = node_param.size[1] - m_header_size[1] - 12;

    if (widget_height>10) {
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    ImGui::Dummy(ImVec2(widget_width,widget_height));

    ed::EndNode();

    ImGui::PopStyleVar();
    ed::PopStyleColor();

    m_resize.draw_resize(fw);
}

float DataNodeGui::drawHeader(float size) {
    auto data = m_data.lock();
    if (!data) return 0.0;

    ImVec2 posc = ImGui::GetCursorPos();

    std::string fullName = data->getClassName();
    if (std::string(data->getTemplateName()).size()) fullName += std::string("<") + data->getTemplateName() + ">";
    std::string short_template_name = data->getClassName() + std::string("<...>");

    double name_size = ImGui::CalcTextSize(data->getName()).x;
    double class_template_size = ImGui::CalcTextSize(fullName.c_str()).x;
    double short_template_size = ImGui::CalcTextSize(short_template_name.c_str()).x;

    ImGui::SetCursorPosX(posc.x + (size - name_size) * 0.5);
    bool save = data->hasFlag(core::BaseDataContainer::NO_SAVE);
    ImColor color;
    if (save) {
        if (data->hasFlag(core::BaseDataContainer::SAVE_XML)) color = ImColor(255,255,0,255);
        else color = ImColor(255,0,0,255);
    } else color = ImColor(0,255,0,255);

    ImGui::TextColored(color,"%s",data->getName());

    //text
    if (size>=(class_template_size + 20)) {
        ImGui::SetCursorPos(ImVec2(posc.x+ size * 0.5 - class_template_size * 0.5,posc.y + 15));
        ImGui::TextColored(color,"%s",fullName.c_str());
    } else if(size>=(short_template_size + 20)) {
        ImGui::SetCursorPos(ImVec2(posc.x + size * 0.5 - short_template_size * 0.5, posc.y + 15));
        ImGui::TextColored(color,"%s",(data->getClassName() + std::string("<...>")).c_str());
    } else {
        ImGui::SetCursorPos(ImVec2(posc.x+ size * 0.5 - 10, posc.y + 15));
        ImGui::TextColored(color,"%s",std::string("...").c_str());
    }

    if (m_export.size()) {
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(size, 0),
        ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    return name_size;
}


void DataNodeGui::drawPins(NodeView * fw, float size) {
    auto data = m_data.lock();
    if (!data) return;

    bool valid = isLocalValid();

    auto pin_data_connection = data->internalData().get_or_create<NodePinGui,DataNodePin>(this);

    float px = ImGui::GetCursorPosX();
    if (pin_data_connection) {
        if (valid) pin_data_connection->draw_in(fw,data->hasInput(),INVALID_ALPHA);
        else pin_data_connection->draw_in(fw,data->hasInput(),VALID_ALPHA);
        ImGui::SameLine();
    }

    if (pin_data_connection) {
        ImGui::SetCursorPosX(px + size - 20);
        if (valid) pin_data_connection->draw_out(fw,true,VALID_ALPHA);
        else pin_data_connection->draw_out(fw,true,INVALID_ALPHA);
    }
}

void DataNodeGui::dragAction(NodeView * fw) {
    auto pos = ed::GetNodePosition(getId());
    setPosition(fw->getContextId(),pos.x,pos.y);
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
}


void DataNodeGui::update_links() {
    auto node = m_data.lock();
    if (!node) return;

    auto pin_data_connection = node->internalData().get_or_create<NodePinGui,DataNodePin>(this);
    pin_data_connection->update_links();
}

void DataNodeGui::renderWidget(int tabs_y, NodeView * fw) {
    auto n = getNode().lock();
    if (n == NULL) return;
    if (! m_show_widget) return;

    ContextParam & node_param = m_params[fw->getContextId()];

    //these infos should not depend on the view since they may be shared byu other node editors
    Vec2d widget_pos;
    widget_pos[0] = node_param.position[0] + 6;
    widget_pos[1] = node_param.position[1] + m_header_size[1] + 16;

    Vec2d widget_size;
    widget_size[0] = node_param.size[0] + 6;
    widget_size[1] = node_param.size[1] - m_header_size[1];

    if (widget_size[1]<=20) return;

    auto view_rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
    if (! view_rect.Overlaps(ImRect(widget_pos[0],
                                    widget_pos[1],
                                    widget_pos[0]+widget_size[0],
                                    widget_pos[1]+widget_size[1]))) return;

    BaseWidget::SPtr widget = getWidget();
    if (widget==NULL) return;

    if (widget_size[1]<=widget->getMinimumHeight()) return;

//    ImVec2 posNow = ImGui::GetCursorPos();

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

//    ImGui::SetCursorPos(posNow) ;
//    ImGui::Dummy(ImVec2(0,0));
}

}
