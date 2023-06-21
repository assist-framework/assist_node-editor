#include <assist/core/visual/drawing/DataNodeGui.h>
#include <assist/core/visual/NodeView.h>


namespace assist::visual
{

void DataNodeGui::ResizeArea::draw(NodeView * fw)
{
    const float RESIZE_PADDING = fw->p_resizePadding.getValue();

	ed::SetNodePosition(getId(), ed::GetNodePosition(m_node->getId())+ ImVec2(-RESIZE_PADDING,-RESIZE_PADDING));

    ed::PushStyleColor(ed::StyleColor_NodeBg, ImColor(0, 0, 0,0));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0);
	ed::BeginNode(m_ID);

	auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNodeBuilder();
	builder.m_IsGroup = true;

	double w = std::max(builder.m_CurrentNode->m_GroupBounds.GetSize().x,m_minimum_size.x + 20);
	double h = std::max(builder.m_CurrentNode->m_GroupBounds.GetSize().y,m_minimum_size.y );

//    w = std::min(m_size[0],w);
//    h = std::min(m_size[1],h);
//	if(!m_savedSizeApplied) //To apply saved size if loaded from view file
//	{
//		w = std::max(w, m_node->getSize()[0]);
//		h = std::max(h, m_node->getSize()[1]);
//		m_savedSizeApplied = true;
//	}

	ImVec2 size_resize(w ,h);

	ImVec2 posHeader = ImGui::GetCursorScreenPos();
	ImGui::Dummy(size_resize);
	builder.m_GroupBounds = ImRect(posHeader, posHeader + size_resize);
	builder.m_GroupBounds.Floor();

	ed::EndNode();
	ImGui::PopStyleVar();
	ed::PopStyleColor();

//	m_node->resize(w,h);
//    this->resize(ed::GetNodeSize(m_ID));
}



void DataNodeGui::draw(NodeView * fw)
{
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

	ed::SetNodePosition(getId(), ImVec2(getPosition()[0],getPosition()[1]));
	ImVec2 pos = ImGui::GetCursorPos();

    std::string fullName = m_data->getClassName();
    if (m_data->getTemplateName().size()) fullName += "<" + m_data->getTemplateName() + ">";

    std::string short_template_name = m_data->getClassName() + std::string("<...>");

    double class_template_size = ImGui::CalcTextSize(fullName.c_str()).x;
    double short_template_size = ImGui::CalcTextSize(short_template_name.c_str()).x;

	double name_size = ImGui::CalcTextSize(m_data->getName().c_str()).x;

	PinIn * pin_in = m_data->internalData().get_or_create<PinIn>(this);
	PinOut * pin_out = m_data->internalData().get_or_create<PinOut>(this);

    bool valid = m_data->isValid();
    int valid_alpha = (valid) ? VALID_ALPHA*2 : INVALID_ALPHA*2;//why do we need to multi by 2 ?

	//pins
    pin_in->draw(fw,valid,valid_alpha);
    ImGui::SameLine();
    float x_min = ImGui::GetCursorPosX();
    ImGui::SetCursorPos(ImVec2(pos.x + (width() - 40 - RESIZE_PADDING - NODE_PADDING.z),pos.y));
    float x_max = ImGui::GetCursorPosX();
    pin_out->draw(fw,valid,valid_alpha);

	//text
    if((x_max-x_min)>=(class_template_size + 20 ))
    {
        ImGui::SetCursorPos(ImVec2(fmax(x_min,x_min + (x_max - x_min - name_size)*0.5 - 20),pos.y));
        ImGui::TextUnformatted(m_data->getName().c_str());

        ImGui::SetCursorPos(
                ImVec2(fmax(x_min,x_min + (x_max - x_min - class_template_size)*0.5  - 20 ), pos.y + 15));
        ImGui::TextUnformatted(fullName.c_str());
    } else if((x_max-x_min)>=(short_template_size + 20 )) {
        ImGui::SetCursorPos(ImVec2(fmax(x_min,x_min + (x_max - x_min - name_size)*0.5  - 20),pos.y));
        ImGui::TextUnformatted(m_data->getName().c_str());

        ImGui::SetCursorPos(ImVec2(fmax(x_min,x_min + (x_max - x_min - name_size)*0.5  - 20), pos.y + 15 ));
        ImGui::TextUnformatted((m_data->getClassName() + std::string("<...>")).c_str());
    } else {
        ImGui::SetCursorPos(ImVec2(fmax(x_min,x_min + (x_max - x_min - name_size)*0.5  - 20),pos.y));
        ImGui::TextUnformatted(m_data->getName().c_str());

        ImGui::SetCursorPos(ImVec2(fmax(x_min,x_min + (x_max - x_min - name_size)*0.5  - 20), pos.y + 15 ));
        ImGui::TextUnformatted(std::string("...").c_str());
    }

    core::Params<bool>* save = dynamic_cast<core::Params<bool>*>(core::utils::getObjectFromName("saveValue",getNode()->getParams()));
    ImVec2 tempPose = ImGui::GetCursorPos();
    ImGui::PushID(save);

    if((x_max-x_min) > (ImGui::CalcTextSize(" Save ").x + fmax(name_size,class_template_size) + 20))
    {
        ImGui::SetCursorPos(ImVec2(x_max - 20 - ImGui::CalcTextSize("Save ").x, pos.y + ImGui::GetTextLineHeight() * 0.4));
        ImGui::TextUnformatted("Save:");
        ImGui::SetCursorPos(ImVec2(x_max - 20, pos.y + ImGui::GetTextLineHeight() * 0.2));
        ImGui::Checkbox("", &(save->beginEdit()));
    }
    else
    {
        ImGui::SetCursorPos(ImVec2(x_max - 20, pos.y + ImGui::GetTextLineHeight() * 0.2));
        ImGui::Checkbox("", &(save->beginEdit()));
    }
    ImGui::PopID();

    ImGui::SetCursorPos(tempPose);




    ImGui::GetWindowDrawList()->AddRectFilled(
			ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(width() - 16 - RESIZE_PADDING - RESIZE_PADDING, 0),
	ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

	ImGui::Spacing();


	ImVec2 posHeader = ImGui::GetCursorScreenPos();
	double header_height = posHeader.y - pos.y + RESIZE_PADDING + RESIZE_PADDING;

	double padding_width = name_size +  80 - NODE_PADDING.x - NODE_PADDING.z;
    double padding_height = height() - (header_height + 16);
    m_resize.setMinimumSize(ImVec2(padding_width+RESIZE_PADDING+RESIZE_PADDING,header_height));


    if (padding_height > ImGui::GetTextLineHeightWithSpacing()) {
        double widget_width = width() - 16 - RESIZE_PADDING - RESIZE_PADDING;
        double widget_height = padding_height;

        //these infos should not depend on the view since they may be shared byu other node editors
        m_widget_pos_x = posHeader.x;
        m_widget_pos_y = posHeader.y;
        m_widget_width = widget_width;
        m_widget_height = widget_height;

        //next time we render the widget in a texture
        m_need_draw = true;

        ImGui::Dummy(ImVec2(widget_width,widget_height));
    } else m_need_draw = false;

	ed::EndNode();

    ImGui::PopStyleVar();
	ed::PopStyleColor();

    m_resize.draw(fw);
}


void DataNodeGui::renderWidget() {
    if (!m_need_draw) return;
    if (m_widget_width<=0) return;
    auto widget = m_data->internalData().get<WidgetData>();

    if (widget==NULL) {
        widget = WidgetFactory::getFactory()->create(m_data);
        if (widget == NULL) return;
        m_data->internalData().set<WidgetData>(widget);
    }

    if (m_widget_height<=widget->getMinimumHeight()) return;
    auto view_rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();

    if (view_rect.Overlaps(ImRect(m_widget_pos_x,m_widget_pos_y,m_widget_pos_x+m_widget_width,m_widget_pos_y+m_widget_height))) {

        double pos_x = (m_widget_pos_x-view_rect.Min.x)/ed::GetCurrentZoom()+8;
        double pos_y = ed::CanvasToScreen(ImVec2(m_widget_pos_x,m_widget_pos_y)).y ;
        double width = m_widget_width/ed::GetCurrentZoom();
        double height = m_widget_height/ed::GetCurrentZoom();

        ImVec2 posNow = ImGui::GetCursorPos();
        ImGui::SetCursorPos(ImVec2(pos_x,pos_y));
        std::string child_name = std::to_string(m_data->getId()) + std::string("Widget");
        ImGui::BeginChild(child_name.c_str(), ImVec2(width,height));

        ImGui::SetWindowFontScale(1/ed::GetCurrentZoom());

        ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPos().x+3,ImGui::GetCursorPos().y+3));
        widget->draw(width-6,height-6);
        ImGui::SetWindowFontScale(1);

        ImGui::EndChild();
        ImGui::SetCursorPos(posNow) ;
    }
}

}
