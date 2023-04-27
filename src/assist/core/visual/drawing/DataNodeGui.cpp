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

	if(!m_savedSizeApplied) //To apply saved size if loaded from view file
	{
		w = std::max(w, m_node->getSize()[0]);
		h = std::max(h, m_node->getSize()[1]);
		m_savedSizeApplied = true;
	}

	ImVec2 size_resize(w ,h);

	ImVec2 posHeader = ImGui::GetCursorScreenPos();
	ImGui::Dummy(size_resize);
	builder.m_GroupBounds = ImRect(posHeader, posHeader + size_resize);
	builder.m_GroupBounds.Floor();

	ed::EndNode();
	ImGui::PopStyleVar();
	ed::PopStyleColor();

	m_node->resize(w,h);
	this->resize(ed::GetNodeSize(m_ID));
}

/// Decode the template name (removing namespaces and class name)
std::string decodeClassName(std::string realname) {
    size_t ntemplate = realname.find_first_of('<');
    if (ntemplate!=std::string::npos) {
        realname = realname.substr(0,ntemplate);
    }

    size_t npos = realname.find_last_of(':');
    if (npos==std::string::npos) return realname;
    else return realname.substr(npos+1,realname.size());
}

void DataNodeGui::draw(NodeView * fw)
{
    auto alpha = fw->p_alpha.getValue();
    ed::PushStyleColor(ed::StyleColor_NodeBg, fw->p_data_color.getValue());
	ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);


	if (ed::IsNodeSelected(m_resize.getId()))
	{
		ed::SelectNode(getId(),true);
		ed::DeselectNode(m_resize.getId());
	}

	auto& editorStyle = ed::GetStyle();
	const ImVec4 & NODE_PADDING = editorStyle.NodePadding;

    const float RESIZE_PADDING = fw->p_resizePadding.getValue();

	ed::BeginNode(m_ID);

	ed::SetNodePosition(getId(), ImVec2(getPosition()[0],getPosition()[1]));
	ImVec2 pos = ImGui::GetCursorPos();

    std::string templateName = "<" + decodeClassName(m_data->getTemplateName()) + ">";
    double class_template_size = ImGui::CalcTextSize(m_data->getClassName().c_str()).x + ImGui::CalcTextSize(templateName.c_str()).x;

	double name_size = ImGui::CalcTextSize(m_data->getName().c_str()).x;

	PinIn * pin_in = m_data->internalData().get_or_create<PinIn>(this);
	PinOut * pin_out = m_data->internalData().get_or_create<PinOut>(this);

	//pins
	pin_in->draw(fw);
    ImGui::SameLine();
    float x_min = ImGui::GetCursorPosX();
	ImGui::SetCursorPos(ImVec2(pos.x + (m_resize.width() - 40 - RESIZE_PADDING - NODE_PADDING.z),pos.y));
    float x_max = ImGui::GetCursorPosX();

	pin_out->draw(fw);

	//text
    if((x_max-x_min)>=(class_template_size + 20 ))
    {
        ImGui::SetCursorPos(ImVec2(fmax(x_min,x_min + (x_max - x_min - name_size)*0.5 - 20),pos.y));
        ImGui::TextUnformatted(m_data->getName().c_str());

        ImGui::SetCursorPos(
                ImVec2(fmax(x_min,x_min + (x_max - x_min - class_template_size)*0.5  - 20 ), pos.y + 15));
        ImGui::TextUnformatted((m_data->getClassName() + templateName).c_str());
    }
    else
    {
        ImGui::SetCursorPos(ImVec2(fmax(x_min,x_min + (x_max - x_min - name_size)*0.5  - 20),pos.y+ImGui::GetTextLineHeight()*0.5));
        ImGui::TextUnformatted(m_data->getName().c_str());

        ImGui::SetCursorPos(
                ImVec2(pos.x, pos.y + 15 ));
        ImGui::TextUnformatted("");
    }

    core::Params<bool>* save = dynamic_cast<core::Params<bool>*>(core::utils::getObjectFromName("saveValue",getNode()->getParams()));
    ImVec2 tempPose = ImGui::GetCursorPos();
    ImGui::PushID((getNode()->getName() + "saveButton").c_str());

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
			ImGui::GetCursorScreenPos() + ImVec2(m_resize.width() - 16 - RESIZE_PADDING - RESIZE_PADDING, 0),
	ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

	ImGui::Spacing();


	ImVec2 posHeader = ImGui::GetCursorScreenPos();
//	ImVec2 posWidgetHeader = ImGui::GetCursorPos();
	double header_height = posHeader.y - pos.y + RESIZE_PADDING + RESIZE_PADDING;


	double padding_width = name_size +  80 - NODE_PADDING.x - NODE_PADDING.z;
	double padding_height = m_resize.height() - (header_height + 16);


    if (padding_height > ImGui::GetTextLineHeightWithSpacing()) {
        m_resize.setMinimumSize(ImVec2(padding_width+RESIZE_PADDING+RESIZE_PADDING,header_height));

        double widget_width = m_resize.width() - 16 - RESIZE_PADDING - RESIZE_PADDING;
        double widget_height = padding_height;

        ImVec2 posWidgetHeader = ImGui::GetCursorPos();
        ImGui::Dummy(ImVec2(m_resize.width()-RESIZE_PADDING-RESIZE_PADDING- NODE_PADDING.x - NODE_PADDING.z,padding_height));

        ImGui::SetCursorPos(posWidgetHeader) ;

        ProxyWidget* proxy = m_data->internalData().get<ProxyWidget>();
        if (proxy==NULL) {
            // no proxy create
            ImGui::GetWindowDrawList()->AddRectFilled(posHeader,posHeader + ImVec2(widget_width, widget_height), ImColor(250, 0, 50), 0);
        }
//        else {
//            ImVec2 textureSize;
//            textureSize.x = proxy->getTextureWidth();
//            textureSize.y = proxy->getTextureHeight();

//            if (proxy->getTextureId()!=0) {
//                ImGui::Image((void*)(intptr_t) proxy->getTextureId(), textureSize); //Draw opengl texture
//            } else {
//                // no proxy create
//                ImGui::GetWindowDrawList()->AddRectFilled(posHeader,posHeader + textureSize, ImColor(250, 0, 50), 0);
//            }
//        }

        auto view_rect = fw->getClipRect();
        if ((posHeader.x>view_rect.Min.x) &&
            (posHeader.x<view_rect.Max.x) &&
            (posHeader.y>view_rect.Min.y) &&
            (posHeader.y<view_rect.Max.y)) {

            double pos_x = (posHeader.x+4-view_rect.Min.x)/ed::GetCurrentZoom();
            double pos_y = ed::CanvasToScreen(posHeader+ImVec2(0,4)).y;
            double width = widget_width/ed::GetCurrentZoom();
            double height = widget_height/ed::GetCurrentZoom();

            //next time we render the widget in a texture
            fw->addRenderTextureNode(m_data,pos_x,pos_y,width,height);
        }
    }

	ed::EndNode();

	ImGui::PopStyleVar();
	ed::PopStyleColor();

    m_resize.draw(fw);
}

}
