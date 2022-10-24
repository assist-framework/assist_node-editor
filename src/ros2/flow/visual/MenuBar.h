#pragma once

#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <ros2/flow/model/BaseNode.h>

#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/helper/PluginRepository.h>
#include <ros2/flow/visual/NodeEdMainWindow.h>
#include <ros2/flow/helper/XmlLoader.h>
#include <ros2/flow/helper/FileRepository.h>
#include <ros2/flow/helper/AdvancedTimer.h>
#include <ros2/flow/helper/Scheduler.h>

namespace ros2::flow::visual {

class MenuBar : public GuiItem {
public:

    MenuBar() {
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

    void doOpen(FlowView * fw) {
        std::string zenity_cmd = "zenity --file-selection --title='Open Flow File' --file-filter='Flow Files *.flow' --filename=";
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

        if (flow::helper::XmlLoader::loadXML(filepath,fw->getContext())) {
            fw->load(filepath);
        }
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

    void print(const ros2::flow::helper::AdvancedTimer::TimeStat & stat, unsigned level) {
        double log = ros2::flow::helper::AdvancedTimer::getStep();
        double total = ros2::flow::helper::AdvancedTimer::getEll();

        for (auto it = stat.m_map.begin();it != stat.m_map.end();it++) {
            double ell = it->second.m_ell / 1000000.0;

            std::stringstream buffer;
            for (unsigned i=0;i<level;i++) buffer << "|";

            ImGui::Text("%s%d",buffer.str().c_str(),level);ImGui::NextColumn();
            ImGui::Text("%d",it->second.m_call);ImGui::NextColumn();
            ImGui::Text("%f",it->second.m_ell * 100.0 / total);ImGui::NextColumn();
            ImGui::Text("%f",ell);ImGui::NextColumn();
            ImGui::Text("%f",it->second.m_call / (double) log);ImGui::NextColumn();
            ImGui::Text("%f",ell / (double) log);ImGui::NextColumn();
            ImGui::Text("%f",ell / (double) it->second.m_call);ImGui::NextColumn();
            ImGui::Text("%s",it->first.c_str());ImGui::NextColumn();

            print(it->second, level+1);
        }
    }

    void draw(FlowView * fw) override {
//        ImGuiIO& io = ImGui::GetIO();

        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("Open")) {
                    doOpen(fw);
                }

                std::string scene = ros2::flow::helper::FileRepository::getScenePath();
                if (! scene.empty()) {
                    if (ImGui::MenuItem("Save")) {
                        doSave(scene,fw);
                    }
                }

                if (ImGui::MenuItem("Save as")) {
                    doSaveAs(fw);
                }

                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("View")) {
                if (ImGui::MenuItem("Zoom to Content")) {
                    ed::NavigateToContent();
                }

                if (ImGui::MenuItem("Edit Style")) {
                    m_showStyleEditor = true;
                }

                if (ImGui::MenuItem("Show Stats")) {
                    m_showStats = true;
                }

                ImGui::EndMenu();
            }


            if (ImGui::BeginMenu("Plugins")) {
                if (ImGui::MenuItem("load...")) {
                    doLoadPlugin();
                }

                std::set<std::string> plugins;
                flow::helper::PluginRepository::getLoadedPlugins(plugins);
                for (auto it=plugins.cbegin();it!=plugins.cend();it++) {
                    if (ImGui::MenuItem((*it).c_str())) {

                    }
                }

                ImGui::EndMenu();
            }


            ImGui::EndMainMenuBar();
        }

        if (m_showStyleEditor)
            ShowStyleEditor(fw);

        if (m_showStats)
            showStats(fw);
        else ros2::flow::helper::AdvancedTimer::deActivate();

        ImGui::SetCursorPosY(20);

//        ImGui::Text("FPS: %.2f (%.2gms)", io.Framerate, io.Framerate ? 1000.0f / io.Framerate : 0.0f);

    }

    void showStats(FlowView * fw) {
        if (! ros2::flow::helper::AdvancedTimer::isActivated())
            ros2::flow::helper::AdvancedTimer::activate();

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
        print(stat, 0 );

        ImGui::EndColumns();

        ImGui::SetCursorPosY(ImGui::GetWindowSize().y-30);

        ImGuiIO& io = ImGui::GetIO();
        auto & data = ros2::flow::helper::Scheduler::getSchedulingData(fw->getWindow());

        ImGui::Text("FPS %f ",io.Framerate);
        ImGui::SameLine();
        ImGui::InputDouble("Ellapsed" ,&data.m_desiredEllapsedTime);


        ros2::flow::helper::AdvancedTimer::clear();

        ImGui::End();
    }

private:
    bool m_showStyleEditor;
    bool m_showStats;
};

}

