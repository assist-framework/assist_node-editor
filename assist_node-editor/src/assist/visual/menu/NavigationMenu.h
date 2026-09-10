#pragma once
#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <node-editor.h>

#include <assist/core/model/Base.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/visual/Utils.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/MenuNodeView.h>

namespace assist::visual::menu {

class NavigationMenu : public BaseMenuNodeEditor {
public:

    NavigationMenu()
    : m_show_debug(false) {}

    void draw(BaseNodeViewer * view) override {
//        ImGui::Checkbox("Save view",&view->get_save_view());ImGui::SameLine();
//        ImGui::Checkbox("Show Flow",&view->get_show_flow());
//        ImGui::Checkbox("Show Signals",&view->get_show_signals());ImGui::SameLine();
//        ImGui::Checkbox("Show Data",&view->get_show_data_links());
//        ImGui::Checkbox("Show Tasks",&view->get_show_tasks());ImGui::SameLine();
//        ImGui::Checkbox("Show Widget",&view->get_show_widget());

        bool b = view->get_show_external();
        if (ImGui::Checkbox("Show external pins", &b)) {
            view->set_show_external(b);
        }

        if(ImGui::Button("Fit all nodes")) {
            ed::NavigateToContent();
        }

        ImGui::SameLine();
        if(ImGui::Button("Fit selection")) {
    //            m_reset_view_later = 1;
            ed::NavigateToSelection(true);
        }

        auto* ctx = view->getContext();
        if (ImGui::Button("Automatic layout")) {
            NodeEditor::update_layout(ctx);
        }
        ImGui::SameLine();
        ImGui::Checkbox("Show diagnostics", &m_show_debug);

        // ImGui::Separator();
        // ImGui::Text("Layout Parameters");

        // ImGui::SliderFloat("Layer spacing", &layerSpacing, 200.0f, 2000.0f);
        // ImGui::SliderFloat("Node spacing",  &nodeSpacing, 10.0f, 200.0f);
        // ImGui::SliderInt("Iterations", &iterations, 1, 20);

//        auto rect = view->getClipRect();

//        ImGui::Text("Location : %f %f %f %f",rect.Min.x
//                                            ,rect.Min.y
//                                            ,rect.Max.x
//                                            ,rect.Max.y);

        ImGui::Separator();
//        ImGui::Separator();

        ImGui::InputText("Search components", &m_filter);
        auto filter = to_lower(m_filter);

        if (filter.size()) ImGui::SetNextItemOpen(true);

        bool fit_to_new_selection = false;

        // for (auto it = NodeEditor::getContext()->getGroups().cbegin(); it != NodeEditor::getContext()->getGroups().cend(); ++it) {
        //     if (! match_filter((*it).get(),filter)) continue;
        //     if (! (*it)->isInContext(view->getContextId())) continue;

        //     if (ImGui::Selectable((*it)->getName())) {
        //         ed::SelectNode((*it)->getId());
        //         ed::NavigateToSelection();
        //     }
        // }

        for (auto n : core::RootContext::getRootContext()->getNodes()) {
            auto node = NodeEditor::toGui(n);
            if (! match_filter(node)) continue;
            // if (! node->isInContext(view->getContextId())) continue;

            if (ImGui::Selectable(node->getName())) {
                ed::SelectNode(node->getId());
                ed::NavigateToSelection();
            }
        }

        if (fit_to_new_selection) {
            ed::NavigateToSelection();
        }
    }

    const char * name() const override { return "Navigation"; }

private:
    std::string m_filter;
    bool m_show_debug;

    bool match_filter(BaseNodeGui * node) {
        if (m_filter.empty()) return true;

        return  to_lower(node->getName()).find(m_filter) != std::string::npos ||
                to_lower(node->getClassName()).find(m_filter) != std::string::npos;
    }

    void drawInNodeED(BaseNodeViewer * fw) override {
        if (m_show_debug)
            drawDebug(fw->getContext());
    }


    void drawDebug(core::ContainerContext* ctx) {
        if (!ctx) return;

        ImDrawList* dl = ImGui::GetWindowDrawList();;

        auto subgraphs = UpdateLayout::buildPreparedSubGraphs(ctx);

        for (const auto& sg : subgraphs)
        {
            // =========================
            // DRAW NODES
            // =========================
            for (auto* n : sg.nodes)
            {
                if (!n) continue;

                auto pos = n->getPosition();
                ImVec2 p(pos[0], pos[1]);

                auto size = UpdateLayout::getNodeSize(n);

                dl->AddRect(
                            p,
                            ImVec2(p.x + size[0], p.y + size[1]),
                        IM_COL32(255, 0, 0, 255),
                        0.0f,
                        0,
                        2.0f
                        );
            }

            // =========================
            // DRAW EDGES
            // =========================
            for (auto& [src, dst] : sg.links)
            {
                if (!src || !dst) continue;

                auto pA = src->getPosition();
                auto pB = dst->getPosition();

                ImVec2 a(pA[0], pA[1]);
                ImVec2 b(pB[0], pB[1]);

                // centre des nodes
                auto sizeA = UpdateLayout::getNodeSize(src);
                auto sizeB = UpdateLayout::getNodeSize(dst);

                a.x += sizeA[0] * 0.5f;
                a.y += sizeA[1] * 0.5f;

                b.x += sizeB[0] * 0.5f;
                b.y += sizeB[1] * 0.5f;

                dl->AddLine(
                            a,
                            b,
                            IM_COL32(255, 0, 0, 255),
                            2.0f
                            );

                // direction
                ImVec2 dir(b.x - a.x, b.y - a.y);
                float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
                if (len > 0.0001f)
                {
                    dir.x /= len;
                    dir.y /= len;

                    // perpendiculaire
                    ImVec2 perp(-dir.y, dir.x);

                    float arrowSize = 10.0f;

                    ImVec2 tip = b;
                    ImVec2 left = ImVec2(
                                b.x - dir.x * arrowSize + perp.x * arrowSize * 0.5f,
                                b.y - dir.y * arrowSize + perp.y * arrowSize * 0.5f
                                );
                    ImVec2 right = ImVec2(
                                b.x - dir.x * arrowSize - perp.x * arrowSize * 0.5f,
                                b.y - dir.y * arrowSize - perp.y * arrowSize * 0.5f
                                );

                    dl->AddTriangleFilled(tip, left, right, IM_COL32(255, 0, 0, 255));
                }
            }
        }
    }

};

}
