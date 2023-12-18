#include <assist/visual/ContextSelection.h>
#include <assist/visual/NodeView.h>

namespace assist::visual {

ContextSelection::ContextSelection(NodeView * )
: m_context_id(0)
, m_select_context_id(0)
, m_showContextSelection(false)
{}

void ContextSelection::showTabs() {
    std::set<unsigned> non_empty_context;
    for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
        DataNodeGui::SPtr gui = (*it)->internalData().get<BaseNodeGui,DataNodeGui>().lock();
        if (! gui) continue;
        gui->getActiveContexts(non_empty_context);
    }

    for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
        NodeTaskGui::SPtr gui = (*it)->internalData().get<BaseNodeGui,NodeTaskGui>().lock();
        if (! gui) continue;
        gui->getActiveContexts(non_empty_context);
    }

    non_empty_context.insert(m_context_id);

    if (non_empty_context.size()>1) {
        ImGui::BeginTabBar("NedeViewConstext",ImGuiTabBarFlags_Reorderable);

        for (auto it = non_empty_context.cbegin(); it != non_empty_context.cend(); ++it) {
            std::stringstream ss;
            ss << (*it);

            int flag = (m_context_id==*it) ? ImGuiTabItemFlags_SetSelected : 0;
            if (ImGui::BeginTabItem(ss.str().c_str(),NULL,flag)) {
                ImGui::EndTabItem();
            }

            if (ImGui::IsItemClicked()) setCid(*it);
        }

        ImGui::EndTabBar();
    }

}

void ContextSelection::draw(NodeView *) {
    if(ImGui::Button("Select Context")) {
        m_showContextSelection = true;
        m_select_context_id = m_context_id;
    }

    if (!m_showContextSelection) return;

    if (!ImGui::Begin("Context", &m_showContextSelection))
    {
        ImGui::End();
        return;
    }


//        ImGui::BeginChild("Selection", ImVec2(0, 0),true );

    core::Context * ctx = core::Context::getRootContext();

//        ImGui::GetWindowDrawList()->AddRectFilled(
//                ImGui::GetCursorScreenPos(),
//                ImGui::GetCursorScreenPos() + ImVec2(ImGui::GetWindowSize().x, ImGui::GetTextLineHeight()),
//                ImColor(150,50,100), ImGui::GetTextLineHeight() * 0.25f);

//    int cid = m_context_id;

    ImGui::Separator();
    if (ImGui::Button("Add to")) {

        std::vector<ed::NodeId> selectedNodes;
        selectedNodes.resize(ed::GetSelectedObjectCount());
        int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
        selectedNodes.resize(nodeCount);

        for(auto node: selectedNodes) {
            BaseNodeGui * nodegui = node.AsPointer<BaseNodeGui>();
            if (!nodegui) continue;

            nodegui->addToContext(m_select_context_id);
        }

        m_context_id = m_select_context_id;
    }
    ImGui::SameLine();
    if (ImGui::InputInt("##ContextIDAdd",&m_select_context_id)) {
        if (m_select_context_id<0) m_select_context_id=0;
    }


    if (m_context_id!=0) {
        if (ImGui::Button("Remove from Context")) {

            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);

            for(auto node: selectedNodes) {
                BaseNodeGui * nodegui = node.AsPointer<BaseNodeGui>();
                if (!nodegui) continue;

                nodegui->delToContext(m_context_id);
            }
        }
    }


    if (m_context_id!=0) {
        ImGui::Separator();

        for (auto it = ctx->getTasks().cbegin(); it != ctx->getTasks().cend(); it++) {
            core::TaskNode::SPtr tn = (*it);

            NodeTaskGui::SPtr nodegui = tn->internalData().get<BaseNodeGui,NodeTaskGui>().lock();
            if (!nodegui) continue;

            ImGui::PushID(nodegui.get());
            std::stringstream ss;
            ss << "##" << nodegui;
            bool b = nodegui->isInContext(m_context_id);
            if (ImGui::Checkbox(ss.str().c_str(), &b)) {
                if (b) nodegui->addToContext(m_context_id);
                else nodegui->delToContext(m_context_id);
            }

            ImGui::SameLine();
            ImGui::Text("%s",tn->getName().c_str());
            ImGui::PopID();
        }

        for (auto it=ctx->getDatas().cbegin();it!=ctx->getDatas().cend();it++) {
            core::BaseDataNode::SPtr bn = (*it);

            DataNodeGui::SPtr nodegui = bn->internalData().get<BaseNodeGui,DataNodeGui>().lock();
            if (!nodegui) continue;

            ImGui::PushID(nodegui.get());
            std::stringstream ss;
            ss << "##" << nodegui;
            bool b = nodegui->isInContext(m_context_id);
            if (ImGui::Checkbox(ss.str().c_str(), &b)) {
                if (b) nodegui->addToContext(m_context_id);
                else nodegui->delToContext(m_context_id);
            }

            ImGui::SameLine();
            ImGui::Text("%s",bn->getName().c_str());
            ImGui::PopID();

//                drawSelectedNode(bn, m_widget_node,m_widget_draw);
        }

//            ImGui::TreePop();
    }

    ImGui::End();
}

}
