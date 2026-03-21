#include "assist/core/model/Base.h"
#include "assist/core/model/Context.h"
#include "assist/visual/drawing/ContextNodeGui.h"
#include "imgui.h"
#include <assist/visual/menu/ContextTab.h>
#include <assist/visual/NodeEditor.h>

namespace assist::visual::menu {

ContextTab::ContextTab()
: m_current_context(core::Context::getRootContext())
{
    m_open_tab.push_back(core::Context::getRootContext());
}

void ContextTab::change_context(NodeView * view, core::ContainerContext * new_context)
{
    m_current_context = new_context;
    view->setContext(m_current_context);
}

bool ContextTab::try_open(core::ContainerContext * context)
{
    auto it = std::find(m_open_tab.begin(), m_open_tab.end(), context);
    if(it == m_open_tab.end()) {
        m_open_tab.push_back(context);
        return true;
    }
    return false;
}

void ContextTab::preDraw(NodeView * view) {
    // Update openned tab
    for(auto n : m_current_context->getNodes()) {
        if(auto gui = NodeEditor::toGui(n)) {
            if(auto context_gui = dynamic_cast<ContextNodeGui*>(gui)) {
                if(context_gui->was_double_clicked()
                && try_open(dynamic_cast<core::ContainerContext*>(n)))
                    change_context(view, m_open_tab.back());
            }
        }   
    }

    // Draw openned tab
    if(ImGui::BeginTabBar("ChildContext", ImGuiTabBarFlags_Reorderable)) {
        auto to_delete = m_open_tab.end();
        for(auto it = m_open_tab.begin(); it != m_open_tab.end(); ++it) {    
            auto context = *it;

            auto name = context->getName();
            if(strlen(name) == 0)
                name = "root";
        
            bool open = true;
            bool* open_ptr = context == m_open_tab[0] ? nullptr : &open;
            auto flag = context == m_current_context ? ImGuiTabItemFlags_SetSelected : 0;

            ImGui::PushID(context);
            if (ImGui::BeginTabItem(name, open_ptr, flag))
                ImGui::EndTabItem();
            
            if (ImGui::IsItemClicked())
                change_context(view, context);
            ImGui::PopID();

            if(!open)
                to_delete = it;
        }
        if(to_delete != m_open_tab.end() 
        && to_delete != m_open_tab.begin() // do not delete root tab
        ) { 
            auto tab_index = to_delete - m_open_tab.begin();

            if(*to_delete == m_current_context)
                change_context(view, m_open_tab[tab_index - 1]);

            m_open_tab.erase(to_delete);
        }
        
        ImGui::EndTabBar();
    }

    // Update breadscrumb
    std::vector<core::ContainerContext*> context_stack;
    context_stack.push_back(m_current_context);

    while(auto node = dynamic_cast<core::BaseNodeContext*>(context_stack.back())) {
        auto parent = node->getContainerContext();
        context_stack.push_back(parent);
    }

    ImGui::Separator();
    
    // Draw breadscrumb
    for (auto it = context_stack.rbegin(); it != context_stack.rend(); ++it) {
        auto context = *it;
        ImGui::SameLine();
        ImGui::Text("/");
        ImGui::SameLine();

        auto name = context->getName();
        if(strlen(name) == 0)
            name = "root";

        ImGui::Text("%s", name);
        if(ImGui::IsItemHovered()) 
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (ImGui::IsItemClicked()) {
            try_open(context);
            change_context(view, context);
        }
    }
}

void ContextTab::draw(NodeView * ) {}

void ContextTab::postDraw(NodeView * ) {}


int c_selection_menu = MenuNodeView::addMenu<ContextTab>();

}
