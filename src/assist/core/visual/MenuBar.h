#pragma once

#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <assist/core/model/Base.h>

#include <assist/core/visual/FlowView.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/core/visual/ImGuiWindow.h>
#include <assist/core/helper/XmlLoader.h>
#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/visual/Stat.h>
#include <assist/core/visual/lib/imfilebrowser.h>

namespace assist::core::visual {



class MenuBar : public GuiItem {
public:

    MenuBar() {
        m_showInternalData = false;
        m_showStyleEditor = false;
        m_showStats = false;
    }

    void ShowStyleEditor(FlowView * fw) {
        if (!ImGui::Begin("Style", &m_showStyleEditor))
        {
            ImGui::End();
            return;
        }

        auto& editorStyle = ed::GetStyle();
        ImGui::TextUnformatted("Values");

        if (ImGui::Button("Reset to defaults"))
            editorStyle = ed::Style();

        ImGui::Spacing();
        ImGui::DragFloat("Alpha", &fw->getAlpha(), 0.01f, 0.0f, 1.0f);
        ImGui::DragFloat("Resize Padding", &fw->getResizePadding(), 0.1f, 0.0f, 40.0f);
        ImGui::DragFloat4("Node Padding", &editorStyle.NodePadding.x, 0.1f, 0.0f, 40.0f);
        ImGui::DragFloat("Node Rounding", &editorStyle.NodeRounding, 0.1f, 0.0f, 40.0f);
        ImGui::DragFloat("Node Border Width", &editorStyle.NodeBorderWidth, 0.1f, 0.0f, 15.0f);
        ImGui::DragFloat("Hovered Node Border Width", &editorStyle.HoveredNodeBorderWidth, 0.1f, 0.0f, 15.0f);
        ImGui::DragFloat("Selected Node Border Width", &editorStyle.SelectedNodeBorderWidth, 0.1f, 0.0f, 15.0f);
        ImGui::DragFloat("Pin Rounding", &editorStyle.PinRounding, 0.1f, 0.0f, 40.0f);
        ImGui::DragFloat("Pin Border Width", &editorStyle.PinBorderWidth, 0.1f, 0.0f, 15.0f);
        ImGui::DragFloat("Link Strength", &editorStyle.LinkStrength, 1.0f, 0.0f, 500.0f);
        //ImVec2  SourceDirection;
        //ImVec2  TargetDirection;
        ImGui::DragFloat("Scroll Duration", &editorStyle.ScrollDuration, 0.001f, 0.0f, 2.0f);
        ImGui::DragFloat("Flow Marker Distance", &editorStyle.FlowMarkerDistance, 1.0f, 1.0f, 200.0f);
        ImGui::DragFloat("Flow Speed", &editorStyle.FlowSpeed, 1.0f, 1.0f, 2000.0f);
        ImGui::DragFloat("Flow Duration", &editorStyle.FlowDuration, 0.001f, 0.0f, 5.0f);
        //ImVec2  PivotAlignment;
        //ImVec2  PivotSize;
        //ImVec2  PivotScale;
        //float   PinCorners;
        //float   PinRadius;
        //float   PinArrowSize;
        //float   PinArrowWidth;
        ImGui::DragFloat("Group Rounding", &editorStyle.GroupRounding, 0.1f, 0.0f, 40.0f);
        ImGui::DragFloat("Group Border Width", &editorStyle.GroupBorderWidth, 0.1f, 0.0f, 15.0f);

        ImGui::Separator();

//        static ImGuiTextFilter filter;
//        filter.Draw("", 0);

        ImGui::Spacing();

        ImGui::PushItemWidth(-160);
        for (int i = 0; i < ed::StyleColor_Count; ++i)
        {
            auto name = ed::GetStyleColorName((ed::StyleColor)i);
//            if (!filter.PassFilter(name))
//                continue;

            ImGui::ColorEdit4(name, &editorStyle.Colors[i].x);
        }
        ImGui::PopItemWidth();

        ImGui::End();
    }

    inline void doOpen(FlowView * fw) {
        fileDialog.Open();

        // (optional) set browser properties
        fileDialog.SetTitle("title");
        fileDialog.SetTypeFilters({ ".flow" });


        if(fileDialog.HasSelected())
        {
            std::cout << "Loading file : " << fileDialog.GetSelected().string() << " ..."<< std::endl;
            helper::XmlLoader::loadXML(fileDialog.GetSelected().string(),fw->getContext());
            fileDialog.ClearSelected();
        }


//        std::string zenity_cmd = "zenity --file-selection --title='Open Flow File' --file-filter='Flow Files *.flow' --filename=";
//        std::filesystem::path scene = assist::core::helper::FileRepository::getScenePath();
//        if (scene.empty()) {
//            zenity_cmd += "$HOME/";
//        } else {
//            zenity_cmd += scene.c_str();
//        }

//        FILE *f = popen(zenity_cmd.c_str(), "r");
//        if (f==NULL) return;

//        char filename_buf[1024];
//        auto res = fgets(filename_buf, 1024, f);
//        if (! res) {
//            std::cerr << "Error fgets" << std::endl;
//            return;
//        }

//        int ret=pclose(f);
//        if(ret<0) {
//            perror("file_name_dialog()");
//            return;
//        }

//        std::string str(filename_buf);
//        str.erase(str.find_last_not_of(" \n\r\t")+1);
//        str.erase(0, str.find_first_not_of(' '));
//        std::filesystem::path filepath(str);

//        if (filepath.empty()) return;

//        if (core::helper::XmlLoader::loadXML(filepath,fw->getContext())) {
//            fw->load(filepath);
//        }
    }

    void doLoadPlugin() {
        std::string zenity_cmd = "zenity --file-selection --title='Open Plugin' --file-filter='Flow Files *.so' --filename='";
        zenity_cmd += assist::core::helper::PluginRepository::getPluginDirPath() + "/*.so'";

        char filename_buf[1024];
        FILE *f = popen(zenity_cmd.c_str(), "r");

        auto res = fgets(filename_buf, 1024, f);
        if (! res) {
//            std::cerr << "Error fgets" << std::endl;
            return;
        }

        int ret=pclose(f);
        if(ret<0) {
            perror("file_name_dialog()");
            return;
        }

        std::string str(filename_buf);
        str.erase(str.find_last_not_of(" \n\r\t")+1);
        str.erase(0, str.find_first_not_of(' '));
        std::filesystem::path filepath(str);

        if (filepath.empty()) return;

        core::helper::PluginRepository::load_plugin(filepath);
    }

    void doSave(std::string scene, FlowView * fw) {
        if (core::helper::XmlLoader::saveXML(scene,fw->getContext())) {
            fw->save(scene);
        }
    }

    void doSaveAs(FlowView * fw) {
        std::string zenity_cmd = "zenity --title='Save flow File' --file-selection --save --filename=";

        std::filesystem::path scene = assist::core::helper::FileRepository::getScenePath();
        if (scene.empty()) {
            zenity_cmd += "$HOME/";
        } else {
            zenity_cmd += scene.c_str();
        }


        char filename_buf[1024];
        FILE *f = popen(zenity_cmd.c_str(), "r");

        auto res = fgets(filename_buf, 1024, f);
        if (! res) {
            std::cerr << "Error fgets" << std::endl;
            return;
        }

        int ret=pclose(f);
        if(ret<0) {
            perror("file_name_dialog()");
            return;
        }

        std::string str(filename_buf);
        str.erase(str.find_last_not_of(" \n\r\t")+1);
        str.erase(0, str.find_first_not_of(' '));
        std::filesystem::path filepath(str);

        if (filepath.empty()) return;

        std::string ext = filepath.extension();
        if (ext != ".flow") filepath += ".flow";

        doSave(filepath,fw);
    }



    void draw(FlowView * fw) override {
//        ImGuiIO& io = ImGui::GetIO();

        fileDialog.Display();
        if(fileDialog.HasSelected())
        {
            std::cout << "Loading file : " << fileDialog.GetSelected().string() << " ..."<< std::endl;
            helper::XmlLoader::loadXML(fileDialog.GetSelected().string(),fw->getContext());
            fileDialog.ClearSelected();
        }

        if (ImGui::BeginMainMenuBar())
		{
			if (ImGui::BeginMenu("File"))
			{
				if (ImGui::MenuItem("Open"))
				{
					doOpen(fw);
				}

				std::string scene = assist::core::helper::FileRepository::getScenePath();
				if (!scene.empty())
				{
					if (ImGui::MenuItem("Save"))
					{
						doSave(scene, fw);
					}
				}

				if (ImGui::MenuItem("Save as"))
				{
					doSaveAs(fw);
				}

				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("View"))
			{
				if (ImGui::MenuItem("Zoom to Content"))
				{
					ed::NavigateToContent();
				}

				if (ImGui::MenuItem("Edit Style"))
				{
					m_showStyleEditor = true;
				}

				if (ImGui::MenuItem("Show Stats"))
				{
					m_showStats = true;
					assist::core::helper::AdvancedTimer::activate();

//                    assist::core::helper::Scheduler::executeAsync([=]() {
//                        assist::core::visual::StateFrame * stat = new assist::core::visual::StateFrame();
//                        auto window_stat = assist::core::visual::MainWindow::create<assist::core::visual::ImGuiMainWindow>("Window Stat", false, 0, stat);
//                        if (window_stat==NULL) std::cerr << "Cannot create stat window" << std::endl;
//                    });
				}

				if (ImGui::MenuItem("Show Internal Data"))
				{
					m_showInternalData = true;
				}

				ImGui::EndMenu();
			}


			if (ImGui::BeginMenu("Plugins"))
			{
				if (ImGui::MenuItem("load..."))
				{
					doLoadPlugin();
				}

				std::set<std::string> plugins;
				core::helper::PluginRepository::getLoadedPlugins(plugins);
				for (auto it = plugins.cbegin(); it != plugins.cend(); it++)
				{
					if (ImGui::MenuItem((*it).c_str()))
					{

					}
				}

				ImGui::EndMenu();
			}

			CustomPluginMethodsContainer * CPMC = fw->getContext()->internalData().get_or_create<CustomPluginMethodsContainer>();
			if ( CPMC && CPMC->getCustomPluginMethods().size())
			{
				if (ImGui::BeginMenu("Plugins methods"))
				{
					for (auto it = CPMC->getCustomPluginMethods().cbegin(); it != CPMC->getCustomPluginMethods().cend(); it++)
					{
						if (ImGui::MenuItem((*it).first.c_str()))
						{
							(*it).second(fw->getContext());
						}
					}
					ImGui::EndMenu();

				}
			}


			MainViewDrawingContainer * MVMC = fw->getContext()->internalData().get_or_create<MainViewDrawingContainer>();
			if ( MVMC && MVMC->getPotentialObjects().size())
			{
				if (ImGui::BeginMenu("Main view"))
				{
					for (auto it = MVMC->getPotentialObjects().cbegin(); it != MVMC->getPotentialObjects().cend(); it++)
					{
						if (ImGui::MenuItem((*it).second.c_str()))
						{
							MVMC->drawPotentialObject(it->first);
						}
					}
					ImGui::EndMenu();

				}
			}

			LeftPaneViewDrawingContainer * LPVMC = fw->getContext()->internalData().get_or_create<LeftPaneViewDrawingContainer>();
			if ( LPVMC && LPVMC->getPotentialObjects().size())
			{
				if (ImGui::BeginMenu("Left pane"))
				{
					for (auto it = LPVMC->getPotentialObjects().cbegin(); it != LPVMC->getPotentialObjects().cend(); it++)
					{
						if (ImGui::MenuItem((*it).second.c_str()))
						{
							LPVMC->drawPotentialObject(it->first);
						}
					}
					ImGui::EndMenu();

				}
			}

            ImGui::EndMainMenuBar();
        }

        if (m_showStyleEditor)
            ShowStyleEditor(fw);

        if (m_showStats) showStats(fw);
		//No need to deactivate it, when the structure has been constructed once, the cost of computing time is very low.
		//If this is used, the -s param never works in blueprint : you need to have the showStat window open to view it.
		//If you don't want a print after you activated it, just toggle the printlog button
//		else fw->getContext()->internalData().get_or_create<assist::core::helper::TimerScheduler>()->stopScheduler();


        if (m_showInternalData)
            showInternalData(fw);

        ImGui::SetCursorPosY(20);

//        ImGui::Text("FPS: %.2f (%.2gms)", io.Framerate, io.Framerate ? 1000.0f / io.Framerate : 0.0f);

    }

    void showInternalData(FlowView * fw) {
        if (!ImGui::Begin("Internal Data", &m_showInternalData)) {
            ImGui::End();
            return;
        }


		if (ImGui::TreeNode("Context"))
		{
			for (auto it=fw->getContext()->internalData().cbegin();it!=fw->getContext()->internalData().cend();it++)
			{
				InternalDataWithParams* IDWP;
                if((IDWP = dynamic_cast<InternalDataWithParams*>(it->second.get())))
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
				else
					ImGui::TextUnformatted(it->second->getName().c_str());
			}
			ImGui::TreePop();
		}

        for (auto it=fw->getContext()->getData().cbegin();it!=fw->getContext()->getData().cend();it++)
		{
            BaseDataNode * node = *it;

            if (ImGui::TreeNode(node->getName().c_str()))
			{
				for (auto it=node->internalData().cbegin();it!=node->internalData().cend();it++)
				{
					InternalDataWithParams* IDWP;
                    if ((IDWP = dynamic_cast<InternalDataWithParams*>(it->second.get())))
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
					else
						ImGui::TextUnformatted(it->second->getName().c_str());

                }
                ImGui::TreePop();
            }
        }

        for (auto it=fw->getContext()->getTasks().cbegin();it!=fw->getContext()->getTasks().cend();it++) {
            TaskNode * node = *it;

            if (ImGui::TreeNode(node->getName().c_str())) {
				for (auto it=node->internalData().cbegin();it!=node->internalData().cend();it++) {
					ImGui::TextUnformatted(it->second->getName().c_str());
				}
                ImGui::TreePop();
            }
        }

        ImGui::End();
    }

    void showStats(FlowView * fw) {
        if (!ImGui::Begin("Stats", &m_showStats))
        {
            ImGui::End();
            return;
        }

		assist::core::helper::TimerScheduler* timeS = fw->getContext()->internalData().get_or_create<assist::core::helper::TimerScheduler>();
		timeS->startScheduler();

		if(ImGui::Checkbox("Print Log",&(timeS->d_printLog.beginEdit())))
			timeS->d_printLog.endEdit();
		ImGui::SameLine();
		if(ImGui::InputInt("Time integration (ms)",&(timeS->d_ellapsed.beginEdit())))
			timeS->d_ellapsed.endEdit();

        ImGui::BeginTable(" ",7,ImGuiTableFlags_Resizable|ImGuiTableFlags_BordersInnerV|ImGuiTableFlags_BordersOuterV);
        ImGui::TableHeadersRow();

		ImGui::TableSetColumnIndex(0);
        ImGui::Text("Level");
		ImGui::TableSetColumnIndex(1);
		ImGui::Text("Nb call");
		ImGui::TableSetColumnIndex(2);
		ImGui::Text("Time (ms)");
		ImGui::TableSetColumnIndex(3);
		ImGui::Text("Chain time (ms)");
		ImGui::TableSetColumnIndex(4);
		ImGui::Text("Time (/call)");
		ImGui::TableSetColumnIndex(5);
		ImGui::Text("Percent (total)");
		ImGui::TableSetColumnIndex(6);
		ImGui::Text("Name");


		const auto & stat = assist::core::helper::AdvancedTimer::getLast();
		double elapsed = 0;
		std::string maxDepth("");
		StateFrame::print(&stat, 0 ,stat.m_ellTotal/1000.0,elapsed,maxDepth);

		ImGui::TableSetColumnWidth(0,std::max(ImGui::CalcTextSize(maxDepth.c_str()).x,ImGui::CalcTextSize("Level").x));
		ImGui::TableSetColumnWidth(1,ImGui::CalcTextSize("Nb call").x);
		ImGui::TableSetColumnWidth(2,ImGui::CalcTextSize("Time (ms)").x);
		ImGui::TableSetColumnWidth(3,ImGui::CalcTextSize("Chain time (ms)").x);
		ImGui::TableSetColumnWidth(4,ImGui::CalcTextSize("Time (/call)").x);
		ImGui::TableSetColumnWidth(5,ImGui::CalcTextSize("Percent (total)").x);


		ImGui::EndTable();
		ImGui::Separator();

		ImGui::BeginTable("TOTALS",4,ImGuiTableFlags_Resizable|ImGuiTableFlags_SizingStretchProp);
		ImGui::TableHeadersRow();

		ImGui::TableSetColumnIndex(0);
		ImGui::Text("TOTAL TIME : %.2f",stat.m_ellTotal/1000.0);
		ImGui::TableSetColumnIndex(1);
		ImGui::Text("IDLE TIME : %.2f",stat.m_ellTotal/1000.0 - elapsed);
		ImGui::TableSetColumnIndex(2);

		ImGui::Text("PERCENT IDLE : %.2f",(1-elapsed/(stat.m_ellTotal/1000.0))*100);

		ImGui::TableSetColumnIndex(3);
		ImGuiIO& io = ImGui::GetIO();
        ImGui::Text("FPS %f ",io.Framerate);
		ImGui::EndTable();

        ImGui::End();
    }

private:
    bool m_showStyleEditor;
    bool m_showStats;
    bool m_showInternalData;

    // create a file browser instance
    ImGui::FileBrowser fileDialog;
};

}

