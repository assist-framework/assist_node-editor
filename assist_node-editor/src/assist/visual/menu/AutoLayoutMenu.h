#pragma once

#include <unordered_map>
#include <vector>
#include <map>
#include <algorithm>
#include <iostream>
#include <unordered_set>

#include <limits>

#include <imgui.h>

#include <assist/visual/MenuNodeView.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/Socket.h>

#if AUTO_LAYOUT_DEBUG
    #define LOG_AL(x) std::cout << "[AutoLayout] " << x << std::endl;
#else
    #define LOG_AL(x)
#endif

namespace assist::visual::menu {

class AutoLayoutMenu : public BaseMenuNodeEditor
{
public:

    const char* name() const override { return "AutoLayout"; }

    void draw(NodeView* view) override
    {
        auto* ctx = view->getContext();
        if (ImGui::Button("Auto Layout")) {
            NodeEditor::getContext()->update_layout(ctx,iterations);

            for (auto n : ctx->getNodes()) {
                auto gui = NodeEditor::toGui(n);
                if(!gui) continue;

                gui->setPosition(gui->get_layout_position());
            }
        }

        ImGui::Separator();
        ImGui::Text("Layout Parameters");

        // ImGui::SliderFloat("Layer spacing", &layerSpacing, 200.0f, 2000.0f);
        // ImGui::SliderFloat("Node spacing",  &nodeSpacing, 10.0f, 200.0f);
        ImGui::SliderInt("Iterations", &iterations, 1, 20);




        // ImGui::Separator();
        // ImGui::Text("SubGraphs: %zu", subgraphs.size());

        // int sid = 0;
        // for (auto& sg : subgraphs)
        // {
        //     if (ImGui::TreeNode((std::string("SubGraph ") + std::to_string(sid)).c_str()))
        //     {
        //         ImGui::Text("Nodes: %zu", sg.nodes.size());
        //         ImGui::Text("Links: %zu", sg.links.size());

        //         ImGui::Separator();
        //         ImGui::Text("Nodes:");
        //         for (auto* n : sg.nodes)
        //             if (n) ImGui::BulletText("%s", n->getName());

        //         ImGui::Separator();
        //         ImGui::Text("Links:");
        //         for (auto& l : sg.links)
        //             ImGui::BulletText("%s -> %s", l.first->getName(), l.second->getName());

        //         ImGui::TreePop();
        //     }
        //     sid++;
        // }
    }
private:
    float layerSpacing = 350.0f;
    float nodeSpacing  = 60.0f;
    int iterations     = 8;
};

}
