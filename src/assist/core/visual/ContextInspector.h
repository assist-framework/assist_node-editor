#pragma once

#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <assist/core/model/Base.h>

#include <assist/core/visual/FlowView.h>
#include <assist/core/visual/drawing/BaseNodeGui.h>
#include <assist/core/visual/WidgetFactory.h>
#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/visual/drawing/NodeTaskGui.h>
#include <assist/core/visual/drawing/DataNodeGui.h>

namespace assist::visual {

class ContextInspector : public GuiItem {
public:

    ContextInspector() {
		m_w = 800;
    }

    void draw_node_menu(BaseNodeGui * gui, bool isSelected) {
        ImGui::PushID(gui);
//            auto start = ImGui::GetCursorScreenPos();

//            if (const auto progress = GetTouchProgress(node.ID))
//            {
//                ImGui::GetWindowDrawList()->AddLine(
//                    start + ImVec2(-8, 0),
//                    start + ImVec2(-8, ImGui::GetTextLineHeight()),
//                    IM_COL32(255, 0, 0, 255 - (int)(255 * progress)), 4.0f);
//            }


        if (ImGui::Selectable(gui->getNode()->getName().c_str(), &isSelected))
        {
			if(ed::GetNodeCount()) //If node editor has been loaded
			{
				if (ImGui::GetIO().KeyCtrl)
				{
					if (isSelected)
						ed::SelectNode(gui->getId(), true);
					else
						ed::DeselectNode(gui->getId());
				}
				else
				{
					ed::SelectNode(gui->getId(), false);
				}

				ed::NavigateToSelection();
			}
			else
			{
				if (ImGui::GetIO().KeyCtrl)
				{
					if (isSelected)
						m_manuallySelectedNodes[gui] = true;
					else
						m_manuallySelectedNodes[gui] = false;
				}
				else
				{
					bool oldValue = m_manuallySelectedNodes[gui];
					for(auto & it : m_manuallySelectedNodes)
					{
						it.second = false;
					}
					m_manuallySelectedNodes[gui] = !oldValue;
				}
			}

        }


        ImGui::PopID();
    }


    void draw(FlowView * fw) {


        ImGui::BeginChild("Selection", ImVec2(0, 0),true );
		double paneWidth = ImGui::GetWindowSize().x;
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(paneWidth, ImGui::GetTextLineHeight()),
            ImColor(ImGui::GetStyle().Colors[ImGuiCol_HeaderActive]), ImGui::GetTextLineHeight() * 0.25f);


		bool atLeastOneSelected = false;
//		ImGui::SameLine();
//		std::cout<<(ed::GetNodeCount() ? "Node editor has been loaded" : "Node editor has not been loaded" )<<std::endl;

		if(ImGui::TreeNodeEx("Tasks",ImGuiTreeNodeFlags_SpanAvailWidth ))
		{

			for (auto it = fw->getContext()->getTasks().cbegin(); it != fw->getContext()->getTasks().cend(); it++)
			{
				core::TaskNode *tn = *it;
				BaseNodeGui *gui = (*it)->internalData().get_or_create<BaseNodeGui, NodeTaskGui>(tn);

				bool isSelected = false;
				if(ed::GetNodeCount())
					isSelected = std::find(fw->selectedNodes().begin(), fw->selectedNodes().end(), gui->getId()) !=
								  fw->selectedNodes().end();
				else
				{
					auto it = m_manuallySelectedNodes.find(gui);
					if(it!=m_manuallySelectedNodes.end())
						isSelected = it->second ;

				}
				atLeastOneSelected |= isSelected;

				draw_node_menu(gui, isSelected);
			}
			ImGui::TreePop();
		}

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(paneWidth, ImGui::GetTextLineHeight()),
            ImColor(ImGui::GetStyle().Colors[ImGuiCol_HeaderActive]), ImGui::GetTextLineHeight() * 0.25f);

		if(ImGui::TreeNodeEx("Data",ImGuiTreeNodeFlags_SpanAvailWidth ))
		{
			for (auto it=fw->getContext()->getData().cbegin();it!=fw->getContext()->getData().cend();it++) {
				core::BaseDataNode* bn = (*it);
				BaseNodeGui * gui = (*it)->internalData().get_or_create<BaseNodeGui,DataNodeGui>(bn);

				bool isSelected = false;
				if(ed::GetNodeCount())
					isSelected = std::find(fw->selectedNodes().begin(), fw->selectedNodes().end(), gui->getId()) !=
								 fw->selectedNodes().end();
				else
				{
					auto it = m_manuallySelectedNodes.find(gui);
					if(it!=m_manuallySelectedNodes.end())
						isSelected = it->second ;
				}
				atLeastOneSelected |= isSelected;

				draw_node_menu(gui,isSelected);
			}

			ImGui::TreePop();
		}
        ImGui::Separator();

//        assist::core::helper


//        ImGui::GetWindowDrawList()->AddRectFilled(
//            ImGui::GetCursorScreenPos(),
//            ImGui::GetCursorScreenPos() + ImVec2(paneWidth, ImGui::GetTextLineHeight()),
//            ImColor(ImGui::GetStyle().Colors[ImGuiCol_HeaderActive]), ImGui::GetTextLineHeight() * 0.25f);

////        ImGui::Spacing();

//        ImGui::SameLine();
//        ImGui::Text("Selection");

////        ImGui::Spacing();
//        ImGui::SameLine();
//        ImGui::SetCursorPosX(ImGui::GetColumnWidth() - 20);
//        if (ImGui::Button("Deselect All"))
//            ed::ClearSelection();

//        ImGui::Separator();

////        ImGui::BeginHorizontal("Selection Stats", ImVec2(paneWidth, 0));
////        ImGui::Text("Changed %d time%s", changeCount, changeCount > 1 ? "s" : "");


////        ImGui::EndHorizontal();
////        ImGui::Indent();
////        for (int i = 0; i < fw->m_selectedNodes.size(); ++i) ImGui::Text("Node (%p)", fw->m_selectedNodes[i].AsPointer());
////        for (int i = 0; i < fw->m_selectedLinks.size(); ++i) ImGui::Text("Link (%p)", fw->m_selectedLinks[i].AsPointer());
////        ImGui::Unindent();

////        if (ImGui::IsKeyPressed(ImGui::GetKeyIndex(ImGuiKey_Z)))
////            for (auto& link : s_Links)
////                ed::Flow(link.ID);

//        for (unsigned i = 0; i < fw->m_selectedNodes.size(); ++i) {
//            BaseNodeGui * node = fw->m_selectedNodes[i].AsPointer<BaseNodeGui>();

//            ImGui::Text("Node (%s)", node->getName().c_str());

//            if (BaseDataNode * dn = dynamic_cast<BaseDataNode*>(node->getNode())) {
//                ImGui::Text("DanaNode Value:");
//                auto data = dn->internalData().get<WidgetData>();
//                if (data) data->draw();
//                else {
//                    auto new_data = WidgetFactory::getFactory()->create(dn);
//                    dn->internalData().set<WidgetData>(new_data);
//                    new_data->draw();
//                }
//                ImGui::Separator();
//            }

//            ImGui::Indent();

//            for (auto it=node->getNode()->getParams().cbegin();it!=node->getNode()->getParams().cend();it++) {
//                core::BaseParameter * params = *it;
//                ImGui::Text("Params (%s)", params->getName().c_str());

//                ImGui::Indent();

//                auto data = params->internalData().get<WidgetData>();

//                if (data == NULL) {
//                    auto new_data = WidgetFactory::getFactory()->create(params);
//                    params->internalData().set<WidgetData>(new_data);
//                    data = new_data;
//                }

//                data->draw();

//                ImGui::Unindent();
//            }

//            ImGui::Unindent();
//            ImGui::Separator();
//        }

		if(!atLeastOneSelected)
		{
			if(ed::GetNodeCount())
				atLeastOneSelected = fw->selectedNodes().size();
			else
			{
				for(auto & obj : m_manuallySelectedNodes)
					atLeastOneSelected |= obj.second;
			}
		}

        if (atLeastOneSelected)
            showSelection(fw,paneWidth);

        ImGui::EndChild();
    }

    void showSelection(FlowView * fw, float paneWidth) {
        ImGui::Separator();
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(paneWidth, ImGui::GetTextLineHeight()),
            ImColor(100,200,100), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Spacing(); ImGui::SameLine();
        ImGui::TextUnformatted("Selection");
		float max_x = ImGui::GetWindowPos().x + paneWidth - 20.0 ;


        //        ImGui::Indent();

//        ImGui::SetCursorPosX(ImGui::GetColumnWidth() - 80);
//        if (ImGui::Button("Deselect All"))
//            ed::ClearSelection();

		if(ed::GetNodeCount())
		{
			for (unsigned i = 0; i < fw->selectedNodes().size(); ++i)
			{
				BaseNodeGui *node = fw->selectedNodes()[i].AsPointer<BaseNodeGui>();
				if (node->getNode() == NULL) continue;

				drawSelectedNode(node, paneWidth, max_x);
			}
		}
		else
		{
			for (auto it = m_manuallySelectedNodes.begin(); it != m_manuallySelectedNodes.end(); ++it)
			{
				if(it->second)
				{
					BaseNodeGui *node = it->first;
					if (node->getNode() == NULL) continue;

					drawSelectedNode(node, paneWidth, max_x);
				}
			}

		}


//            ImGui::Unindent();
//            ImGui::Separator();
    }

    void drawSelectedNode(BaseNodeGui * node, float /*paneWidth*/,float max_x) {
		if (ImGui::TreeNode(node->getNode()->getName().c_str())) {
//            ImGui::Text(node->getNode()->getName().c_str());

			if (core::BaseDataContainer * dn = dynamic_cast<core::BaseDataContainer*>(node->getNode())) {
				if (ImGui::TreeNode("Value")) {

					auto data = dn->internalData().get<WidgetData>();
					if (data) data->draw(max_x-ImGui::GetCursorScreenPos().x,-1);
					else {
						auto new_data = WidgetFactory::getFactory()->create(dn);
						dn->internalData().set<WidgetData>(new_data);
						new_data->draw(max_x-ImGui::GetCursorScreenPos().x,-1);
					}

					ImGui::TreePop();
				}
//                    ImGui::Separator();
			}

			for (auto it=node->getNode()->getParams().cbegin();it!=node->getNode()->getParams().cend();it++) {
				auto params = *it;

				if (ImGui::TreeNode(params->getName().c_str())) {
					auto data = params->internalData().get<WidgetData>();

					if (data == NULL) {
						auto new_data = WidgetFactory::getFactory()->create(params);
						params->internalData().set<WidgetData>(new_data);
						data = new_data;
					}

					data->draw(max_x-ImGui::GetCursorScreenPos().x,-1);

					ImGui::TreePop();
				}
			}

			if (ImGui::TreeNode("Parametric internal data"))
			{
				for (auto it = node->getNode()->internalData().cbegin(); it != node->getNode()->internalData().cend(); it++)
				{
					InternalDataWithParams *IDWP;
                    if ((IDWP = dynamic_cast<InternalDataWithParams *>(it->second.get())))
					{
						if (ImGui::TreeNode(it->second->getName().c_str()))
						{
							for (auto it = IDWP->getParams().cbegin();
								 it != IDWP->getParams().cend(); it++)
							{
								auto params = *it;

								if (ImGui::TreeNode(params->getName().c_str()))
								{
									auto data = params->internalData().get<WidgetData>();

									if (data == NULL)
									{
										auto new_data = WidgetFactory::getFactory()->create(params);
										params->internalData().set<WidgetData>(new_data);
										data = new_data;
									}

									data->draw(-1, -1);

									ImGui::TreePop();
								}
							}
							ImGui::TreePop();

						}

					}
				}
				ImGui::TreePop();
			}

			ImGui::TreePop();
		}
	}



private:
//    int m_steps;


	float m_w;
	std::unordered_map<BaseNodeGui *, bool> m_manuallySelectedNodes; //No need for shared pointed because if there is no nodeEditor, the item cannot be deleted;
};

}

