#pragma once

#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <ros2/flow/model/BaseNode.h>

#include <ros2/flow/visual/FlowView.h>

namespace ros2::flow::visual {

class MenuBar : public GuiItem {
public:

    void draw(FlowView * fw) override {
        ImGuiIO& io = ImGui::GetIO();

        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("Open")) {

                } else if (ImGui::MenuItem("Save")) {

                }
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }

        ImGui::SetCursorPosY(20);

//        ImGui::Text("FPS: %.2f (%.2gms)", io.Framerate, io.Framerate ? 1000.0f / io.Framerate : 0.0f);

    }

};

}

