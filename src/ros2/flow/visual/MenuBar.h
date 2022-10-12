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

namespace ros2::flow::visual {

class MenuBar : public GuiItem {
public:

    MenuBar() {
        showStyleEditor = false;
    }

    void ShowStyleEditor(FlowView * fw, bool* show = nullptr) {
        if (!ImGui::Begin("Style", show))
        {
            ImGui::End();
            return;
        }

        auto& editorStyle = ed::GetStyle();
        ImGui::TextUnformatted("Values");

        if (ImGui::Button("Reset to defaults"))
            editorStyle = ed::Style();

        ImGui::Spacing();
        ImGui::DragFloat("Alpha", &fw->Alpha, 0.01f, 0.0f, 1.0f);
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

    void draw(FlowView * fw) override {
//        ImGuiIO& io = ImGui::GetIO();

        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("Open")) {
                    char filename[1024];
                    FILE *f = popen("zenity --file-selection --title='Open Flow File' --file-filter='Flow Files *.flow'", "r");

                    auto res = fgets(filename, 1024, f);
//                    if (res) {
//                        std::cerr << "Error fgets" << std::endl;
//                        return;
//                    }
                    int ret=pclose(f);
                    if(ret<0) perror("file_name_dialog()");

                    std::cout << "FILE NAME" << filename << std::endl;
                }

                if (ImGui::MenuItem("Save as")) {
                    char filename[1024];
                    FILE *f = popen("zenity --title='Save flow File' --file-selection --save", "r");

                    auto res = fgets(filename, 1024, f);
//                    if (res) {
//                        std::cerr << "Error fgets" << std::endl;
//                        return;
//                    }

                    int ret=pclose(f);
                    if(ret<0) perror("file_name_dialog()");

                    std::cout << "FILE NAME" << filename << std::endl;
                }

                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("View")) {
                if (ImGui::MenuItem("Zoom to Content")) {
                    ed::NavigateToContent();
                }

                if (ImGui::MenuItem("Edit Style")) {
                    showStyleEditor = true;
                }

                ImGui::EndMenu();
            }


            if (ImGui::BeginMenu("Plugins")) {
                if (ImGui::MenuItem("load...")) {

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

        if (showStyleEditor)
            ShowStyleEditor(fw,&showStyleEditor);

        ImGui::SetCursorPosY(20);

//        ImGui::Text("FPS: %.2f (%.2gms)", io.Framerate, io.Framerate ? 1000.0f / io.Framerate : 0.0f);

    }

private:
    bool showStyleEditor;
};

}

