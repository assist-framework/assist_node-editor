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
#include <assist/core/visual/Utils.h>

namespace assist::core::visual {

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

		auto * mainViewContainer = core::Context::getRootContext()->internalData().get_or_create<assist::core::visual::MainViewDrawingContainer>();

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

