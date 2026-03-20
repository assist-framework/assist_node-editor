#include <assist/visual/menu/ContextTab.h>
#include <assist/visual/NodeEditor.h>

namespace assist::visual::menu {

ContextTab::ContextTab()
: m_current_context(core::Context::getRootContext())
, m_edited(false)
, m_context_changed(false)
{}

void ContextTab::preDraw(NodeView * view) {
    std::vector<core::ContainerContext*> context_stack;
    context_stack.push_back(m_current_context);

    while(auto node = dynamic_cast<core::BaseNodeContext*>(context_stack.back())) {
        auto parent = node->getContainerContext();
        context_stack.push_back(parent);
    }

    std::vector<core::ContainerContext*> child_context;
    
    for(auto n : m_current_context->getNodes()) {
        if(auto context = dynamic_cast<core::ContainerContext*>(n))
            child_context.push_back(context);
    }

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
            view->setContext(context);
            m_current_context = context;
        }
    }

    ImGui::BeginTabBar("ChildContext");
    for(auto context : child_context) {
        if (ImGui::BeginTabItem(context->getName()))
            ImGui::EndTabItem();

        auto name = context->getName();
        if(strlen(name) == 0)
            name = "root";

        if (ImGui::IsItemClicked()) {
            view->setContext(context);
            m_current_context = context;
        }
        
    }
    ImGui::EndTabBar();

}

void ContextTab::draw(NodeView * ) {}

void ContextTab::postDraw(NodeView * ) {}


int c_selection_menu = MenuNodeView::addMenu<ContextTab>();

}
