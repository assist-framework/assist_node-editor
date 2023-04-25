#include <assist/core/visual/drawing/NodeTaskGui.h>
#include <assist/core/visual/NodeView.h>


namespace assist::visual {

bool DataLinkIn::canConnect(Connectable * c) {
    if (auto node = dynamic_cast<DataNodeGui*>(c)) {
        return m_link->canConnect(node->getDataNode());
    } else if (auto link_inout = dynamic_cast<DataLinkInOut*>(c)) {
        return m_link->canConnect(static_cast<core::BaseDataLinkInOut*>(link_inout->getLink()));
    } else if (auto link_inout = dynamic_cast<DataOut*>(c)) {
        return m_link->canConnect(link_inout->getData());
    }
    return false;
}


void DataLinkIn::connect(Connectable * c) {
    if (auto node = dynamic_cast<DataNodeGui*>(c)) {
        m_link->connect(node->getDataNode());
    } else if (auto link_inout = dynamic_cast<DataLinkInOut*>(c)) {
        m_link->connect(static_cast<core::BaseDataLinkInOut*>(link_inout->getLink()));
    } else if (auto link_inout = dynamic_cast<DataOut*>(c)) {
        m_link->connect(link_inout->getData());
    }
}

bool DataLinkInOut::canConnect(Connectable * c) {
    if (auto node = dynamic_cast<DataNodeGui*>(c)) {
        return m_link->canConnect(node->getDataNode());
    } else if (auto link_inout = dynamic_cast<DataLinkInOut*>(c)) {
        return m_link->canConnect(static_cast<core::BaseDataLinkInOut*>(link_inout->getLink()));
    } else if (auto link_inout = dynamic_cast<DataOut*>(c)) {
        return m_link->canConnect(link_inout->getData());
    }
    return false;
}

void DataLinkInOut::connect(Connectable * c) {
    if (auto node = dynamic_cast<DataNodeGui*>(c)) {
        m_link->connect(node->getDataNode());
    } else if (auto link_inout = dynamic_cast<DataLinkInOut*>(c)) {
        m_link->connect(static_cast<core::BaseDataLinkInOut*>(link_inout->getLink()));
    } else if (auto link_inout = dynamic_cast<DataOut*>(c)) {
        m_link->connect(link_inout->getData());
    }
}


void NodeTaskGui::draw(NodeView * fw)
{
	auto size = ed::GetNodeSize(getId());

    auto alpha = fw->p_alpha.getValue();
    ed::PushStyleColor(ed::StyleColor_NodeBg, fw->p_task_color.getValue());
	ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

	NodeTaskGui* data = m_node->internalData().get<BaseNodeGui,NodeTaskGui>();
	ed::SetNodePosition(getId(),ImVec2(data->getPosition()[0],data->getPosition()[1]));

	ed::BeginNode(m_ID);


	std::string taskType = std::string("TaskNode<") + m_node->getClassName() + std::string(">");


	ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - ImGui::CalcTextSize(m_node->getName().c_str()).x * 0.5 - 10);
	ImGui::TextUnformatted(m_node->getName().c_str());
	ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - ImGui::CalcTextSize(taskType.c_str()).x * 0.5 - 10);
	ImGui::TextUnformatted(taskType.c_str());

	ImGui::Spacing();
	ImGui::GetWindowDrawList()->AddRectFilled(
			ImGui::GetCursorScreenPos(),
			ImGui::GetCursorScreenPos() + ImVec2(size.x - 15, 0),
            fw->p_alpha.getValue(), ImGui::GetTextLineHeight() * 0.25f);

	ImGui::Spacing();

//        ImGui::BeginChild("input", ImVec2(100, 100),ImGuiWindowFlags_NoMove|ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoScrollbar);
//        ImGui::BeginColumns("pins",2,ImGuiOldColumnFlags_GrowParentContentsSize|ImGuiOldColumnFlags_NoResize);
	float sz_signals_in = 0;
	float sz_signals_out = 0;

	ImVec2 pos ;


	pos = ImGui::GetCursorPos();;
	for (auto it = m_node->getSignaIn().cbegin(); it != m_node->getSignaIn().cend(); it++)
	{
		core::SignalIn *link = *it;
		SignalPinGui *data_link = link->internalData().get_or_create<SignalPinGui, SignalPinIn>(link); //!SEG FAULT
		float calc = data_link->draw(fw, size.x);
		sz_signals_in = std::max(sz_signals_in, calc);

	}
	float signalMaxY = ImGui::GetCursorPosY();

	ImGui::SetCursorPosY(pos.y);

	for (auto it = m_node->getSignalOut().cbegin(); it != m_node->getSignalOut().cend(); it++)
	{
		core::SignalOut *link = *it;
		SignalPinGui *data_link = link->internalData().get_or_create<SignalPinGui, SignalPinOut>(link);
		float calc = data_link->draw(fw, size.x);
		sz_signals_out = std::max(sz_signals_out, calc);

	}

	signalMaxY = std::max(signalMaxY, ImGui::GetCursorPosY());
	ImGui::SetCursorPosY(signalMaxY);


	if((m_node->getSignalOut().size() + m_node->getSignaIn().size()) && (m_node->getInOutputLinks().size() || (m_node->getInputLinks().size() + m_node->getOutputLinks().size())))
	{
		ImGui::GetWindowDrawList()->AddRectFilled(
				ImGui::GetCursorScreenPos(),
				ImGui::GetCursorScreenPos() + ImVec2(size.x - 15, 0),
				ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

		ImGui::Spacing();
	}


	float sz_inout = 0;

	for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
		core::BaseDataLinkInOut * link = *it;
		DataLinkGui * data_link = link->internalData().get_or_create<DataLinkGui,DataLinkInOut>(link); //!SEG FAULT
		float calc = data_link->draw(fw,size.x);
		sz_inout = std::max(sz_inout,calc);
	}

	if(m_node->getInOutputLinks().size() && (m_node->getInputLinks().size() + m_node->getOutputLinks().size()) )
	{
		ImGui::GetWindowDrawList()->AddRectFilled(
				ImGui::GetCursorScreenPos(),
				ImGui::GetCursorScreenPos() + ImVec2(size.x - 15, 0),
				ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

		ImGui::Spacing();
	}


	pos = ImGui::GetCursorPos();

	float sz_in = 0;
	for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
		core::BaseDataLinkIn * link = *it;
		DataLinkGui * data_link = link->internalData().get_or_create<DataLinkGui,DataLinkIn>(link);
		float calc = data_link->draw(fw,size.x);
		sz_in = std::max(sz_in,calc);
	}

	ImGui::SetCursorPosY(pos.y);
	float sz_out = 0;

    for (auto it=m_node->getOutputData().cbegin();it!=m_node->getOutputData().cend();it++) {
        core::BaseDataLinkContainer * data = *it;
        DataOut * data_link = data->internalData().get_or_create<DataLinkGui,DataOut>(data);
        float calc = data_link->draw(fw,size.x);
        sz_out = std::max(sz_out,calc);
    }

    for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
        core::BaseDataLinkOut * link = *it;
        DataLinkOut * data_link = link->internalData().get_or_create<DataLinkGui,DataLinkOut>(link);
        float calc = data_link->draw(fw,size.x);
        sz_out = std::max(sz_out,calc);
    }

	ImGui::SetCursorPos(pos);
	ImGui::Dummy(ImVec2(std::max(std::max(sz_in+sz_out+100,sz_inout+70),sz_signals_in+sz_signals_out+100),1));

	ed::EndNode();

	ImGui::PopStyleVar();
    ed::PopStyleColor();
}
}
