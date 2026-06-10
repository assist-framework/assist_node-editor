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
#include <assist/visual/NodeView.h>

namespace assist::visual::menu {

class NavigationMenu : public BaseMenuNodeEditor {
public:

    NavigationMenu()
    : m_show_debug(false) {}

    void draw(NodeView * view) override {
        ImGui::Checkbox("Save view",&view->get_save_view());ImGui::SameLine();
        ImGui::Checkbox("Show Flow",&view->get_show_flow());
        ImGui::Checkbox("Show Signals",&view->get_show_signals());ImGui::SameLine();
        ImGui::Checkbox("Show Data",&view->get_show_data_links());
        ImGui::Checkbox("Show Tasks",&view->get_show_tasks());ImGui::SameLine();
        ImGui::Checkbox("Show Widget",&view->get_show_widget());

        bool b = view->d_show_external.getValue();
        if (ImGui::Checkbox("Show external Pins",&b)) {
            view->d_show_external.setValue(b);
        }

        if(ImGui::Button("Fit View")) {
            ed::NavigateToContent();
        }

        ImGui::SameLine();
        if(ImGui::Button("Fit selection")) {
    //            m_reset_view_later = 1;
            ed::NavigateToSelection(true);
        }

        auto* ctx = view->getContext();
        if (ImGui::Button("Auto Layout")) {
            NodeEditor::update_layout(ctx);
        }
        ImGui::SameLine();
        ImGui::Checkbox("Show Debug",&m_show_debug);

        // ImGui::Separator();
        // ImGui::Text("Layout Parameters");

        // ImGui::SliderFloat("Layer spacing", &layerSpacing, 200.0f, 2000.0f);
        // ImGui::SliderFloat("Node spacing",  &nodeSpacing, 10.0f, 200.0f);
        // ImGui::SliderInt("Iterations", &iterations, 1, 20);

        auto rect = view->getClipRect();

        ImGui::Text("Location : %f %f %f %f",rect.Min.x
                                            ,rect.Min.y
                                            ,rect.Max.x
                                            ,rect.Max.y);

        ImGui::Separator();
//        ImGui::Separator();


    ImGui::InputText("Filter", &m_filter);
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

    for (auto n : core::Context::getRootContext()->getNodes()) {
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

    void drawInNodeED(NodeView * fw) override {
        if (m_show_debug)
            NodeEditor::drawDebug(fw->getContext());
    }

};

}
