#pragma once

#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <ros2/flow/model/Base.h>

#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/helper/PluginRepository.h>
#include <ros2/flow/visual/ImGuiWindow.h>
#include <ros2/flow/helper/XmlLoader.h>
#include <ros2/flow/helper/FileRepository.h>
#include <ros2/flow/helper/AdvancedTimer.h>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/visual/Stat.h>
#include <ros2/flow/visual/lib/imfilebrowser.h>

namespace ros2::flow::visual {




class CustomPluginMethodsContainer : public InternalDataContainer::InternalData
{
public:
	CustomPluginMethodsContainer() = default;
	virtual ~CustomPluginMethodsContainer() = default;

	void addCustomMethod(std::string tn, CustomContextPluginMethods& method) {
		auto it = m_customMethods.find(tn);
		if (it == m_customMethods.cend())
		{
			m_customMethods.insert(std::make_pair(tn,method));
		}
		else
		{
			std::cout<<"ERROR : custom method "<<tn<<" already in the context"<<std::endl;
		}
	}

	void delCustomMethod(std::string tn) {
		auto it = m_customMethods.find(tn);
		if (it == m_customMethods.cend()) return;
		m_customMethods.erase(it);
	}

	const std::map<std::string,CustomContextPluginMethods>  & getCustomPluginMethods() const { return m_customMethods; }


private:
	std::map<std::string,CustomContextPluginMethods> m_customMethods;
};



class MainViewDrawingContainer : public InternalDataContainer::InternalData
{
public:
	MainViewDrawingContainer() = default;
	virtual ~MainViewDrawingContainer() = default;

	void addCustomMethod(std::string tn, CustomViewPluginMethods& method) {
		auto it = m_customMethods.find(tn);
		if (it == m_customMethods.cend())
		{
			m_customMethods.insert(std::make_pair(tn,method));
		}
		else
		{
			std::cout<<"ERROR : custom method "<<tn<<" already in the context"<<std::endl;
		}
	}

	void delCustomMethod(std::string tn) {
		auto it = m_customMethods.find(tn);
		if (it == m_customMethods.cend()) return;
		m_customMethods.erase(it);
	}

	const std::map<std::string,CustomViewPluginMethods>  & getCustomPluginMethods() const { return m_customMethods; }


private:
	std::map<std::string,CustomViewPluginMethods> m_customMethods;
};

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
//        std::filesystem::path scene = ros2::flow::helper::FileRepository::getScenePath();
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

//        if (flow::helper::XmlLoader::loadXML(filepath,fw->getContext())) {
//            fw->load(filepath);
//        }
    }

    void doLoadPlugin() {
        std::string zenity_cmd = "zenity --file-selection --title='Open Plugin' --file-filter='Flow Files *.so' --filename='";
        zenity_cmd += ros2::flow::helper::PluginRepository::getPluginDirPath() + "/*.so'";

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

        flow::helper::PluginRepository::load_plugin(filepath);
    }

    void doSave(std::string scene, FlowView * fw) {
        if (flow::helper::XmlLoader::saveXML(scene,fw->getContext())) {
            fw->save(scene);
        }
    }

    void doSaveAs(FlowView * fw) {
        std::string zenity_cmd = "zenity --title='Save flow File' --file-selection --save --filename=";

        std::filesystem::path scene = ros2::flow::helper::FileRepository::getScenePath();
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

				std::string scene = ros2::flow::helper::FileRepository::getScenePath();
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
					ros2::flow::helper::AdvancedTimer::activate();

//                    ros2::flow::helper::Scheduler::executeAsync([=]() {
//                        ros2::flow::visual::StateFrame * stat = new ros2::flow::visual::StateFrame();
//                        auto window_stat = ros2::flow::visual::MainWindow::create<ros2::flow::visual::ImGuiMainWindow>("Window Stat", false, 0, stat);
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
				flow::helper::PluginRepository::getLoadedPlugins(plugins);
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
			if ( MVMC && MVMC->getCustomPluginMethods().size())
			{
				if (ImGui::BeginMenu("Main view"))
				{
					for (auto it = MVMC->getCustomPluginMethods().cbegin(); it != MVMC->getCustomPluginMethods().cend(); it++)
					{
						if (ImGui::MenuItem((*it).first.c_str()))
						{
							(*it).second(fw);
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
        else ros2::flow::helper::AdvancedTimer::deActivate();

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
				if(IDWP = dynamic_cast<InternalDataWithParams*>(it->second.get()))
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
					if(IDWP = dynamic_cast<InternalDataWithParams*>(it->second.get()))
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

        ImGui::Columns(8, nullptr, false);

//        std::cout << "=================================================================================================" << std::endl;

        ImGui::Text("Level");ImGui::NextColumn();
        ImGui::Text("nb call");ImGui::NextColumn();
        ImGui::Text("call(avr)");ImGui::NextColumn();
        ImGui::Text("time(ms)");ImGui::NextColumn();
        ImGui::Text("time(call)");ImGui::NextColumn();
        ImGui::Text("time(avr)");ImGui::NextColumn();
        ImGui::Text("percent");ImGui::NextColumn();
        ImGui::Text("name");ImGui::NextColumn();


        const auto & stat = ros2::flow::helper::AdvancedTimer::getStat();
        StateFrame::print(stat, 0 );

        ImGui::EndColumns();

        ImGui::SetCursorPosY(ImGui::GetWindowSize().y-30);

        ImGuiIO& io = ImGui::GetIO();
//        auto & data = ros2::flow::helper::Scheduler::getSchedulingData(fw->getWindow());

        ImGui::Text("FPS %f ",io.Framerate);
//        ImGui::SameLine();
//        ImGui::InputDouble("Ellapsed" ,&data.m_desiredEllapsedTime);


        ros2::flow::helper::AdvancedTimer::clear();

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

