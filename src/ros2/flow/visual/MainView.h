#pragma once

#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <ros2/flow/model/Base.h>

#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/visual/WidgetFactory.h>
#include <ros2/flow/helper/BackTrace.h>
#include <ros2/flow/helper/AdvancedTimer.h>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/visual/drawing/NodeTaskGui.h>
#include <ros2/flow/visual/drawing/DataNodeGui.h>
#include <ros2/flow/visual/Utils.h>

namespace ros2::flow::visual {

class MainView : public GuiItem {
public:

    MainView() = default;

	~MainView() = default;

    void draw(FlowView * fw) override
	{

		auto mainViewID = ImGui::GetID("Main view");
		ImGui::PushID(mainViewID);


		auto availableContentSize = ImGui::GetContentRegionAvail();
		ImGui::BeginChild("Selection", availableContentSize,true,ImGuiWindowFlags_MenuBar );
		ImGui::BeginTabBar("MainTabBar");

		auto * mainViewContainer = flow::Context::getRootContext()->internalData().get_or_create<ros2::flow::visual::MainViewDrawingContainer>();

		auto & main_gui_items = mainViewContainer->getDrawnObjects();
		auto & main_gui_items_names = mainViewContainer->getPotentialObjects();

		std::list<GuiItem* > m_objectToDelete;

		for (auto it = main_gui_items.begin(); it != main_gui_items.end(); ++it )
		{
			if(it->second)
			{
				if(ImGui::BeginTabItem(main_gui_items_names.at(it->first).c_str(),&(it->second)))
				{
					it->first->draw(fw);
					ImGui::EndTabItem();
				}
			}
			else
				m_objectToDelete.push_back(it->first);
		}

		ImGui::EndTabBar();
		ImGui::EndChild();
		ImGui::PopID();



		for (auto it = m_objectToDelete.begin(); it != m_objectToDelete.end(); ++it )
		{
			mainViewContainer->delDrawnObject(*it);
		}


	}
};

}

