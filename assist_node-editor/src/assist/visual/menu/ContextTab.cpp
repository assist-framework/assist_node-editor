#include "assist/core/model/Base.h"
#include "assist/core/model/Context.h"
#include "assist/visual/drawing/ContextNodeGui.h"
#include "imgui.h"
#include <assist/visual/menu/ContextTab.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/BaseNodeViewer.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/core/model/nodes/BaseNodeContext.h>
#include <algorithm>
#include <cstddef>
#include <unordered_set>

namespace assist::visual::menu {

ContextTab::ContextTab() {
    try_open(core::RootContext::getRootContext());
}

bool ContextTab::contextAlive(core::ContainerContext* candidate, core::ContainerContext* root) {
    if (!candidate || !root) return false;
    if (candidate == root) return true;
    std::vector<core::ContainerContext*> work{root};
    std::unordered_set<core::ContainerContext*> visited;
    while (!work.empty()) {
        auto* context = work.back();
        work.pop_back();
        if (!context || !visited.insert(context).second) continue;
        for (auto* node : context->getNodes()) {
            if (auto* nested = dynamic_cast<core::BaseNodeContext*>(node)) {
                if (static_cast<core::ContainerContext*>(nested) == candidate) return true;
                work.push_back(nested);
            }
        }
    }
    return false;
}

void ContextTab::try_open(core::ContainerContext* context, BaseNodeGui* frame) {
    if (!context) return;
    const auto it = std::find_if(m_open_tab.begin(), m_open_tab.end(),
        [context, frame](const Tab& tab) {
            return tab.context == context && tab.frame == frame;
        });
    if (it != m_open_tab.end()) return;
    Tab tab;
    tab.context = context;
    tab.frame = frame;
    if (frame) tab.lifetime = frame->popupLifetime();
    m_open_tab.push_back(tab);
}

void ContextTab::navigate(BaseNodeViewer* view, const Tab& tab) {
    if (!view) return;
    auto* root = view->getNavigationRoot();
    if (!root) root = core::RootContext::getRootContext();
    if (!contextAlive(tab.context, root)) return;
    if (tab.frame) {
        if (!tab.lifetime.expired()) view->enterFrame(tab.frame);
    } else {
        view->setContext(tab.context);
    }
}

void ContextTab::preDraw(BaseNodeViewer* view) {
    if (!view) return;
    auto* root = view->getNavigationRoot();
    if (!root) root = core::RootContext::getRootContext();
    // Tabs are non-owning. Evict destroyed ASSIST contexts and SOFA frames.
    m_open_tab.erase(std::remove_if(m_open_tab.begin(), m_open_tab.end(),
        [root](const Tab& tab) {
            if (tab.context == root && !tab.frame) return false;
            if (root != core::RootContext::getRootContext()
                && tab.context == core::RootContext::getRootContext()) return true;
            return !contextAlive(tab.context, root)
                || (tab.frame && tab.lifetime.expired());
        }), m_open_tab.end());
    if (m_open_tab.empty()) try_open(root);

    // Read navigation state, not the previous frame's double-click flag.
    auto* context = view->getContext();
    auto* frame = view->getOpenedFrame();
    if (context && contextAlive(context, root)) {
        try_open(context);
        if (frame) try_open(context, frame);
    }
    const auto isActive = [context, frame](const Tab& tab) {
        return tab.context == context && tab.frame == frame;
    };
    std::size_t closed = m_open_tab.size();
    if (ImGui::BeginTabBar("ChildContext", ImGuiTabBarFlags_Reorderable)) {
        for (std::size_t i = 0; i < m_open_tab.size(); ++i) {
            const Tab tab = m_open_tab[i];
            const bool isRoot = tab.context == root && !tab.frame;
            const char* name = tab.frame ? tab.frame->getName()
                                         : tab.context->getName();
            if (!name || !*name) name = "root";
            bool open = true;
            ImGui::PushID(tab.frame ? static_cast<const void*>(tab.frame)
                                   : static_cast<const void*>(tab.context));
            const bool shown = ImGui::BeginTabItem(name, isRoot ? nullptr : &open,
                isActive(tab) ? ImGuiTabItemFlags_SetSelected : 0);
            if (shown) ImGui::EndTabItem();
            if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && open)
                navigate(view, tab);
            ImGui::PopID();
            if (!open) closed = i;
        }
        ImGui::EndTabBar();
    }
    if (closed < m_open_tab.size() && closed != 0) {
        const bool activeClosed = isActive(m_open_tab[closed]);
        const Tab parentTab = m_open_tab[closed - 1];
        m_open_tab.erase(m_open_tab.begin() + static_cast<std::ptrdiff_t>(closed));
        if (activeClosed) navigate(view, parentTab);
    }

    ImGui::Separator();
    if (!context || !contextAlive(context, root)) return;
    // Breadcrumb ancestry stays model-based; append a focused SOFA subframe.
    std::vector<core::ContainerContext*> chain;
    std::unordered_set<core::ContainerContext*> seen;
    for (auto* cursor = context; cursor && seen.insert(cursor).second;) {
        chain.push_back(cursor);
        if (cursor == root) break;
        auto* group = dynamic_cast<core::BaseNodeContext*>(cursor);
        cursor = group ? group->getContainerContext() : nullptr;
    }
    std::reverse(chain.begin(), chain.end());
    for (auto* ancestor : chain) {
        ImGui::SameLine();
        ImGui::TextUnformatted("/");
        ImGui::SameLine();
        const char* name = ancestor->getName();
        if (!name || !*name) name = "root";
        ImGui::PushID(ancestor);
        ImGui::TextUnformatted(name);
        if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (ImGui::IsItemClicked()) {
            try_open(ancestor);
            view->setContext(ancestor);
        }
        ImGui::PopID();
    }
    if (frame) {
        ImGui::SameLine();
        ImGui::TextUnformatted("/");
        ImGui::SameLine();
        ImGui::TextUnformatted(frame->getName());
    }
}

void ContextTab::draw_children_menu(BaseNodeViewer * view, std::vector<core::ContainerContext*> const& siblings)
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
            view->setContext(me);
            ImGui::CloseCurrentPopup();
        }
    }
}

void ContextTab::draw(BaseNodeViewer * ) {}

void ContextTab::postDraw(BaseNodeViewer * ) {}


int c_selection_menu = MenuNodeView::addMenu<ContextTab>();

}
