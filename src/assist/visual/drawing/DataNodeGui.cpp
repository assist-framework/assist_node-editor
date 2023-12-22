#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/NodeView.h>


namespace assist::visual
{

void DataNodeGui::ResizeArea::draw(unsigned cid, NodeView * fw)
{
    if (ed::IsNodeSelected(getId())) {
        ed::SelectNode(m_node->getId(),true);
        ed::DeselectNode(getId());
    }

    const float RESIZE_PADDING = fw->p_resizePadding.getValue();

    ed::SetNodePosition(getId(), ed::GetNodePosition(m_node->getId())+ ImVec2(-RESIZE_PADDING,-RESIZE_PADDING)*0.5);

    ed::PushStyleColor(ed::StyleColor_GroupBorder, ImColor(0, 0, 0,0));
    ed::PushStyleColor(ed::StyleColor_GroupBg, ImColor(0, 0, 0,0));
//    ed::PushStyleColor(ed::StyleColor_NodeBg, ImColor(0, 0, 0,0));
//    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0);
	ed::BeginNode(m_ID);

	auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNodeBuilder();
	builder.m_IsGroup = true;


    Vec2d size = m_node->getSize(cid);

    double w = std::max((float) size[0]-16,m_minimum_size.x);
    double h = std::max((float) size[1]-16,m_minimum_size.y);

    ImVec2 size_resize(w ,h );

	ImVec2 posHeader = ImGui::GetCursorScreenPos();
	ImGui::Dummy(size_resize);
	builder.m_GroupBounds = ImRect(posHeader, posHeader + size_resize);
	builder.m_GroupBounds.Floor();

	ed::EndNode();
//	ImGui::PopStyleVar();
    ed::PopStyleColor();
    ed::PopStyleColor();

//    m_size = m_node->d_size.getValue();
}



void DataNodeGui::draw(unsigned cid,NodeView * fw) {
    auto data = m_data.lock();
    if (!data) return;

    ContextParam & node_param = m_params[cid];

    auto alpha = fw->p_alpha.getValue();
    ed::PushStyleColor(ed::StyleColor_NodeBg, fw->p_data_color.getValue());
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

//    int type = m_data->getTypeInfo().hash_code();
//    unsigned char R = (type & 0xff);
//    unsigned char G = (type & 0xff00) >> 8;
//    unsigned char B = (type & 0xff0000) >> 16;
//    unsigned char A = alpha / 255;
//    ImColor color(R,G,B,255);

//    ed::PushStyleColor(ed::StyleColor_NodeBg, color);
//	ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

//	if (ed::IsNodeSelected(m_resize.getId()))
//	{
//		ed::SelectNode(getId(),true);
//		ed::DeselectNode(m_resize.getId());
//	}

	auto& editorStyle = ed::GetStyle();
	const ImVec4 & NODE_PADDING = editorStyle.NodePadding;

    const float RESIZE_PADDING = fw->p_resizePadding.getValue();

	ed::BeginNode(m_ID);

    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));
    ImVec2 posc = ImGui::GetCursorPos();

    std::string fullName = data->getClassName();
    if (data->getTemplateName().size()) fullName += "<" + data->getTemplateName() + ">";

    std::string short_template_name = data->getClassName() + std::string("<...>");

    double class_template_size = ImGui::CalcTextSize(fullName.c_str()).x;
    double short_template_size = ImGui::CalcTextSize(short_template_name.c_str()).x;

    double name_size = ImGui::CalcTextSize(data->getName().c_str()).x;

    PinIn::SPtr pin_in = data->internalData().get_or_create<PinIn>(this,this).lock();
    PinOut::SPtr pin_out = data->internalData().get_or_create<PinOut>(this,this).lock();

    bool valid = data->isValid();
    int valid_alpha = (valid) ? VALID_ALPHA*2 : INVALID_ALPHA*2;//why do we need to multi by 2 ?

	//pins
    pin_in->draw(fw,valid,valid_alpha);
    ImGui::SameLine();
    float x_min = ImGui::GetCursorPosX();
    ImGui::SetCursorPos(ImVec2(posc.x + (node_param.size[0] - 40 - RESIZE_PADDING - NODE_PADDING.z),posc.y));
    float x_max = ImGui::GetCursorPosX();
    pin_out->draw(fw,valid,valid_alpha);

    ImGui::SetCursorPos(ImVec2(x_min, posc.y));
    ImGui::TextUnformatted(data->getName().c_str());

	//text
    if((x_max-x_min)>=(class_template_size + 20 )) {
        ImGui::SetCursorPos(ImVec2(x_min,posc.y + 15));
        ImGui::TextUnformatted(fullName.c_str());
    } else if((x_max-x_min)>=(short_template_size + 20 )) {
        ImGui::SetCursorPos(ImVec2(x_min,posc.y + 15));
        ImGui::TextUnformatted((data->getClassName() + std::string("<...>")).c_str());
    } else {
        ImGui::SetCursorPos(ImVec2(x_min, posc.y + 15));
        ImGui::TextUnformatted(std::string("...").c_str());
    }

    auto p = data->getParam("saveValue").lock();
    core::Params<bool>::SPtr save = std::dynamic_pointer_cast<core::Params<bool>>(p);

    ImVec2 tempPose = ImGui::GetCursorPos();
    ImGui::PushID(save.get());

    if((x_max-x_min) > (ImGui::CalcTextSize(" Save ").x + fmax(name_size,class_template_size) + 20))
    {
        ImGui::SetCursorPos(ImVec2(x_max - 20 - ImGui::CalcTextSize("Save ").x, posc.y + ImGui::GetTextLineHeight() * 0.4));
        ImGui::TextUnformatted("Save:");
        ImGui::SetCursorPos(ImVec2(x_max - 20, posc.y + ImGui::GetTextLineHeight() * 0.2));

        bool b = save->getValue();
        if (ImGui::Checkbox("", &b)) save->setValue(b);
    }
    else
    {
        ImGui::SetCursorPos(ImVec2(x_max - 20, posc.y + ImGui::GetTextLineHeight() * 0.2));

        bool b = save->getValue();
        if (ImGui::Checkbox("", &b)) save->setValue(b);
    }
    ImGui::PopID();

    double header_height = ImGui::GetCursorPos().y - posc.y;

    ImGui::SetCursorPos(tempPose);

    ImGui::GetWindowDrawList()->AddRectFilled(
			ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0] - 16 - RESIZE_PADDING, 0),
	ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

	ImGui::Spacing();

    ImVec2 posHeader = ImVec2(node_param.position[0],node_param.position[1]);//ImGui::GetCursorPos();

//    double padding_width = name_size  - NODE_PADDING.x - NODE_PADDING.z;
//    double padding_height = ;


    ImVec2 minimumSize = ImVec2(name_size + 32 + RESIZE_PADDING,
                                header_height + 11 + RESIZE_PADDING);
    m_resize.setMinimumSize(minimumSize);

    if (node_param.size[0]<minimumSize[0] || node_param.size[1]<minimumSize[1]) {
        node_param.size[0] = minimumSize[0];
        node_param.size[1] = minimumSize[1];
    }

    double widget_width = node_param.size[0] - 16 - RESIZE_PADDING * 0.5;
    double widget_height = node_param.size[1] - header_height - 28 - RESIZE_PADDING * 0.5;

    //these infos should not depend on the view since they may be shared byu other node editors
    node_param.widget_pos[0] = posHeader.x + 6;
    node_param.widget_pos[1] = posHeader.y + header_height + 20;
    node_param.widget_size[0] = widget_width + 6 - RESIZE_PADDING * 0.5;
    node_param.widget_size[1] = widget_height + 6 - RESIZE_PADDING * 0.5;

    ImGui::Dummy(ImVec2(widget_width - RESIZE_PADDING * 0.5,widget_height- RESIZE_PADDING * 0.5));

    m_need_draw = (node_param.size[1] - header_height)>50;

	ed::EndNode();

    ImGui::PopStyleVar();
	ed::PopStyleColor();

//    m_resize.resize(d_size.getValue());
    m_resize.draw(cid,fw);
}


void DataNodeGui::renderWidget(unsigned cid, int tabs_y) {
    auto data = m_data.lock();
    if (!data) return;

    if (!m_need_draw) return;

    ContextParam & node_param = m_params[cid];

    if (node_param.widget_size[0]<=0) return;

    auto view_rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
    if (! view_rect.Overlaps(ImRect(node_param.widget_pos[0],
                                    node_param.widget_pos[1],
                                    node_param.widget_pos[0]+node_param.widget_size[0],
                                    node_param.widget_pos[1]+node_param.widget_size[1]))) return;

    WidgetData::SPtr widget = data->internalData().get<WidgetData>().lock();
    if (widget==NULL) {
        widget = WidgetFactory::getFactory()->create(data);
        if (widget == NULL) return;
        data->internalData().set<WidgetData>(widget);
    }

    if (node_param.widget_size[1]<=widget->getMinimumHeight()) return;

    ImVec2 posNow = ImGui::GetCursorPos();

//    std::cout << "POSNOW = " << posNow.y << " screen_y " << screen_y << std::endl;

    double pos_x = (node_param.widget_pos[0] - view_rect.Min.x)/ed::GetCurrentZoom();
//    double pos_y = ed::CanvasToScreen(ImVec2(m_widget_pos_x,m_widget_pos_y)).y - screen_y;
    double pos_y = (node_param.widget_pos[1] - view_rect.Min.y)/ed::GetCurrentZoom() + tabs_y;
    double width = node_param.widget_size[0]/ed::GetCurrentZoom();
    double height = node_param.widget_size[1]/ed::GetCurrentZoom();

    ImGui::SetCursorPos(ImVec2(pos_x,pos_y));

    std::string child_name = std::to_string(data->getId()) + std::string("Widget");
    ImGui::BeginChild(child_name.c_str(), ImVec2(width,height));
        ImGui::SetWindowFontScale(1/ed::GetCurrentZoom());
//        ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPos().x+3,ImGui::GetCursorPos().y+3));
        widget->draw_widget(width-6,height-6);
        ImGui::SetWindowFontScale(1);
    ImGui::EndChild();

    ImGui::SetCursorPos(posNow) ;
}

}
