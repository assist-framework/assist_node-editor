#include "assist/core/model/Base.h"
#include "assist/core/model/Context.h"
#include "assist/visual/drawing/ContextNodeGui.h"
#include "imgui.h"
#include <assist/visual/menu/ContextTab.h>
#include <assist/visual/NodeEditor.h>

namespace assist::visual::menu {

ContextTab::ContextTab()
{
    m_open_tab.push_back(core::Context::getRootContext());
}

void ContextTab::change_context(NodeView * view, core::ContainerContext * new_context)
{
    view->setContext(new_context);
}

void ContextTab::try_open(core::ContainerContext * context)
{
    auto it = std::find(m_open_tab.begin(), m_open_tab.end(), context);
    if(it == m_open_tab.end())
        m_open_tab.push_back(context);
}

void ContextTab::preDraw(NodeView * view) {
    std::vector<core::ContainerContext*> children;

    auto current_context = view->getContext();

    // Update openned tab
    for(auto n : current_context->getNodes()) {
        if(auto gui = dynamic_cast<ContextNodeGui*>(NodeEditor::toGui(n))) {
            auto node = dynamic_cast<core::ContainerContext*>(n);
            children.push_back(node);
            if(gui->was_double_clicked()) {
                try_open(node);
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
            auto flag = context == current_context ? ImGuiTabItemFlags_SetSelected : 0;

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

            if(*to_delete == current_context)
                change_context(view, m_open_tab[tab_index - 1]);

            m_open_tab.erase(to_delete);
        }
        
        ImGui::EndTabBar();
    }

    ImGui::Separator();

    // Update breadscrumb
    std::vector<core::ContainerContext*> context_stack;
    context_stack.push_back(current_context);
    
    while(auto node = dynamic_cast<core::BaseNodeContext*>(context_stack.back())) {
        auto parent = node->getContainerContext();
        context_stack.push_back(parent);
    }
    
    // Draw breadscrumb
    while(context_stack.size() > 0) {
        auto context = context_stack.back();
        context_stack.pop_back();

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
            if(context_stack.size() == 0) { // current context
                ImGui::OpenPopup("Go to");
            } else {
                try_open(context);
                change_context(view, context);
            }
        }

        if(context_stack.size() == 0 
        && children.size() > 0
        && ImGui::BeginPopup("Go to")) {
            draw_children_menu(view, children);
            ImGui::EndPopup();
        }
    }
}

void ContextTab::draw_children_menu(NodeView * view, std::vector<core::ContainerContext*> const& siblings)
{
    for(auto me : siblings) {
        std::vector<core::ContainerContext*> children;

        for(auto n : me->getNodes()) {
            auto node = dynamic_cast<core::ContainerContext*>(n);
            if(!node) continue;
            children.push_back(node);
        }
        
        if(children.size() == 0) {
            ImGui::MenuItem(me->getName());
        } else {
            if(ImGui::BeginMenu(me->getName())) {
                draw_children_menu(view, children);
                ImGui::EndMenu();
            }
        }
        if(ImGui::IsItemClicked()) {
            try_open(me);
            change_context(view, me);
            ImGui::CloseCurrentPopup();
        }
    }
}

void ContextTab::draw(NodeView * ) {}

void ContextTab::postDraw(NodeView * ) {}


int c_selection_menu = MenuNodeView::addMenu<ContextTab>();

}
