#include <assist/visual/menu/ContextSelection.h>
#include <assist/visual/NodeView.h>

namespace assist::visual::menu {

ContextSelection::ContextSelection()
: m_edited(false)
, m_context_changed(false)
{}

void ContextSelection::preDraw(NodeView * view) {
    std::set<std::string> non_empty_context;
    // for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
    //     DataNodeGui::SPtr gui = (*it)->internalData().get<BaseNodeGui,DataNodeGui>();
    //     if (! gui) continue;
    //     gui->getActiveContexts(non_empty_context);
    // }

    // for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
    //     NodeTaskGui::SPtr gui = (*it)->internalData().get<BaseNodeGui,NodeTaskGui>();
    //     if (! gui) continue;
    //     gui->getActiveContexts(non_empty_context);
    // }

    const auto & nodes = core::Context::getRootContext()->getNodes();
    for (auto it=nodes.cbegin();it!=nodes.cend();it++) {
        BaseNodeGui::SPtr gui = NodeEditor::toGui(*it);
        if (! gui) continue;
        gui->getActiveContexts(non_empty_context);
    }

    non_empty_context.insert(view->getContextId());

    if (non_empty_context.size()>1) {
        ImGui::BeginTabBar("NeedViewContext",ImGuiTabBarFlags_Reorderable);

        for (auto it = non_empty_context.cbegin(); it != non_empty_context.cend(); ++it) {
            std::string ss = (*it).empty() ? "Main" : *it;

            int flag = (view->getContextId()==*it) ? ImGuiTabItemFlags_SetSelected : 0;
            if (ImGui::BeginTabItem(ss.c_str(),NULL,flag)) {
                ImGui::EndTabItem();
            }

            if (ImGui::IsItemClicked()) view->setCid(*it);
        }

        ImGui::EndTabBar();
    }

}

void ContextSelection::draw(NodeView * view) {
    m_context_changed = false;

//        ImGui::BeginChild("Selection", ImVec2(0, 0),true );

    core::Context * ctx = core::Context::getRootContext();

//        ImGui::GetWindowDrawList()->AddRectFilled(
//                ImGui::GetCursorScreenPos(),
//                ImGui::GetCursorScreenPos() + ImVec2(ImGui::GetWindowSize().x, ImGui::GetTextLineHeight()),
//                ImColor(150,50,100), ImGui::GetTextLineHeight() * 0.25f);

//    int cid = m_context_id;

    if (! m_edited)
        strncpy(m_buffer,view->getContextId().c_str(),255);

    if (ImGui::InputText("Context",m_buffer,255)) {
        m_edited = true;
    }

    std::vector<ed::NodeId> selectedNodes;
    selectedNodes.resize(ed::GetSelectedObjectCount());
    int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
    selectedNodes.resize(nodeCount);

    ImGui::Separator();

    bool same_line = false;
    if (m_edited && !view->getContextId().empty()) {
        if (ImGui::Button("Rename")) {
            for (auto it = ctx->getNodes().cbegin(); it != ctx->getNodes().cend(); it++) {
                core::BaseNode::SPtr tn = *it;

                BaseNodeGui::SPtr nodegui = tn->internalData().get<BaseNodeGui>();
                if (!nodegui) continue;
                bool b = nodegui->isInContext(view->getContextId());
                if (! b) continue;

                nodegui->moveToContext(view->getContextId(),m_buffer);
            }

            view->setCid(m_buffer);
        }
        same_line=true;
    }

    if (m_edited && selectedNodes.size()) {
        if (same_line) ImGui::SameLine();

        if (ImGui::Button("Add selection")) {
            for(auto node: selectedNodes) {
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                nodegui->addToContext(view->getContextId(),m_buffer);
            }

            view->setCid(m_buffer);
        }
        same_line = true;
    } else {
        ImGui::Text("Select a node to associate to the context");
    }

    if (selectedNodes.size() && !view->getContextId().empty()) {
        if (same_line) ImGui::SameLine();
        if (ImGui::Button("Remove selection")) {
            for(auto node: selectedNodes) {
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                nodegui->delToContext(view->getContextId());
            }
        }
        same_line = true;
    }

    if (! view->getContextId().empty()) {
        if (same_line) ImGui::Separator();

        for (auto it = ctx->getNodes().cbegin(); it != ctx->getNodes().cend(); it++) {
            core::BaseNode::SPtr tn = *it;

            BaseNodeGui::SPtr nodegui = tn->internalData().get<BaseNodeGui>();
            if (!nodegui) continue;
            bool b = nodegui->isInContext(view->getContextId());
            if (! b) continue;

            ImGui::PushID(nodegui.get());
            std::stringstream ss;
            ss << "##" << nodegui;
            if (ImGui::Checkbox(ss.str().c_str(), &b)) {
                nodegui->delToContext(view->getContextId());
            }

            ImGui::SameLine();
            bool s = true;
            if (ed::IsNodeSelected(nodegui->getId())) ImGui::Selectable(tn->getName().c_str(),&s);
            else ImGui::Text("%s",tn->getName().c_str());
            ImGui::PopID();
        }

        ImGui::Separator();

        for(auto node: selectedNodes) {
            NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
            if (!actiongui) continue;
            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
            if (!nodegui) continue;

            bool b = nodegui->isInContext(view->getContextId());
            if (b) continue;

            // core::BaseNode::SPtr basenode = nodegui->getNode().lock();
            // if (!basenode) continue;

            ImGui::PushID(nodegui);
            std::stringstream ss;
            ss << "##" << nodegui;
            if (ImGui::Checkbox(ss.str().c_str(), &b)) {
                nodegui->addToContext(std::string(""),view->getContextId());
            }

            ImGui::SameLine();

            bool s = true;
            ImGui::Selectable(nodegui->getName().c_str(),&s);

            ImGui::PopID();
        }

        for (auto it=ctx->getNodes().cbegin();it!=ctx->getNodes().cend();it++) {
            core::BaseNode::SPtr bn = *it;

            BaseNodeGui::SPtr nodegui = bn->internalData().get<BaseNodeGui>();
            if (!nodegui) continue;
            bool b = nodegui->isInContext(view->getContextId());
            if (b) continue;
            if (ed::IsNodeSelected(nodegui->getId())) continue;

            ImGui::PushID(nodegui.get());
            std::stringstream ss;
            ss << "##" << nodegui;
            if (ImGui::Checkbox(ss.str().c_str(), &b)) {
                nodegui->addToContext(std::string(""),view->getContextId());
            }

            ImGui::SameLine();
            ImGui::Text("%s",bn->getName().c_str());
            ImGui::PopID();
        }
    } else {
        if (same_line) ImGui::Separator();

        for(auto node: selectedNodes) {
            NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
            if (!actiongui) continue;
            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
            if (!nodegui) continue;

            bool s = true;
            ImGui::Selectable(nodegui->getName().c_str(),&s);
        }
    }
}

void ContextSelection::postDraw(NodeView * view) {
    if (m_context_changed) {
        std::vector<ed::NodeId> selectedNodes;
        selectedNodes.resize(ed::GetSelectedObjectCount());
        int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
        selectedNodes.resize(nodeCount);

        bool empty_selection = true;

//        std::vector<BaseNodeGui *> deselect;
        for(auto node: selectedNodes) {
            NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
            if (!actiongui) continue;
            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
            if (!nodegui) continue;

            if (nodegui->isInContext(view->getContextId())) empty_selection = false;
//            else deselect.push_back(nodegui);
        }

        if (empty_selection) ed::NavigateToContent(false);
        else {
//            for(auto node: deselect) ed::DeselectNode(node->getId());
            ed::NavigateToSelection(false);
//            for(auto node: deselect) ed::SelectNode(node->getId());
        }
    }
}


int c_selection_menu = MenuNodeView::addMenu<ContextSelection>();

}
