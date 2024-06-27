#include <assist/visual/SelectionInsight.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/NodeView.h>

namespace assist::visual {

SelectionInsight::SelectionInsight()
: m_height_selection(0)
, m_bottom_height_selection(0)
//, m_widget(NULL)
{
    memset(m_filter,0,256);
}

void SelectionInsight::draw(visual::MainWindow * /*mw*/,NodeView * view) {
//    if (m_widget){
//        if (m_height_selection==0) {
//            m_height_selection = ImGui::GetContentRegionAvail().y*0.6;
//            m_bottom_height_selection = ImGui::GetContentRegionAvail().y - m_height_selection - 10;

//        }
//        Splitter("##Selection_Splitter", false, 4.0f, &m_height_selection, &m_bottom_height_selection, 200.0f, 100.0f);
//        m_bottom_height_selection=ImGui::GetContentRegionAvail().y - m_height_selection - 10;

//        ImGui::BeginChild("SelectionInsight", ImVec2(ImGui::GetContentRegionAvail().x-5, m_height_selection),true);
//            showSelection(view);
//        ImGui::EndChild();

//        ImGui::BeginChild("WidgetInsight", ImVec2(ImGui::GetContentRegionAvail().x-5, m_bottom_height_selection),true);
//            showWidget(mw);
//        ImGui::EndChild();
//    } else {
//        ImGui::BeginChild("SelectionInsight", ImVec2(ImGui::GetContentRegionAvail().x-5, ImGui::GetContentRegionAvail().y),true);
//            showSelection(view);
//        ImGui::EndChild();
//    }

    if (m_height_selection==0) {
        m_height_selection = ImGui::GetContentRegionAvail().y*0.6;
        m_bottom_height_selection = ImGui::GetContentRegionAvail().y - m_height_selection - 10;
    }

    Splitter("##Selection_Splitter", false, 4.0f, &m_height_selection, &m_bottom_height_selection, 200.0f, 100.0f);
    m_bottom_height_selection=ImGui::GetContentRegionAvail().y - m_height_selection - 10;

    ImGui::BeginChild("SelectionInsight", ImVec2(ImGui::GetContentRegionAvail().x-5, m_height_selection),true);
        showNavigation(view);
    ImGui::EndChild();

    ImGui::BeginChild("WidgetInsight", ImVec2(ImGui::GetContentRegionAvail().x-5, m_bottom_height_selection),true);
        showSelection(view);
    ImGui::EndChild();

}

void SelectionInsight::showNavigation(NodeView * view) {
    ImGui::InputText("Filter", m_filter, 256);
    auto filter = to_lower(m_filter);

//    double paneWidth = ImGui::GetWindowSize().x;

//    ImGui::GetWindowDrawList()->AddRectFilled(
//            ImGui::GetCursorScreenPos(),
//            ImGui::GetCursorScreenPos() + ImVec2(paneWidth, ImGui::GetTextLineHeight()),
//            ImColor(100,000,100), ImGui::GetTextLineHeight() * 0.25f);

    if (filter.size()) ImGui::SetNextItemOpen(true);

    ImGui::Spacing(); ImGui::SameLine();
//    if (ImGui::TreeNode("Nodes")) {
        bool fit_to_new_selection = false;
        core::Context * root = core::Context::getRootContext();
        for (auto it = root->getDatas().cbegin(); it != root->getDatas().cend(); ++it) {
            if (!filter.empty()) {
                auto match = to_lower((*it)->getName()).find(filter) != std::string::npos ||
                             to_lower((*it)->getClassName()).find(filter) != std::string::npos;
                if (! match) continue;
            }

            DataNodeGui::SPtr gui = (*it)->internalData().get<BaseNodeGui,DataNodeGui>();
            if (gui) {
                if (! gui->isInContext(view->getContextId())) continue;

                bool selected = ed::IsNodeSelected(gui->getId());
                if (ImGui::Selectable((*it)->getName().c_str(), selected)) {
                    if (!selected) fit_to_new_selection = true;
                    ed::SelectNode(gui->getId());
                }
            }
        }

        for (auto it = root->getTasks().cbegin(); it != root->getTasks().cend(); ++it) {
            if (!filter.empty()) {
                auto match = to_lower((*it)->getName()).find(filter) != std::string::npos ||
                             to_lower((*it)->getClassName()).find(filter) != std::string::npos;
                if (! match) continue;
            }

            NodeTaskGui::SPtr gui = (*it)->internalData().get<BaseNodeGui,NodeTaskGui>();
            if (gui) {
                if (! gui->isInContext(view->getContextId())) continue;

                bool selected = ed::IsNodeSelected(gui->getId());
                if (ImGui::Selectable((*it)->getName().c_str(), selected)) {
                    if (!selected) fit_to_new_selection = true;
                    ed::SelectNode(gui->getId());
                }
            }
        }


//        ImGui::TreePop();

        if (fit_to_new_selection) {
            ed::NavigateToSelection();
        }
//    } else {
//        memset(m_filter,0,256);
//    }
}

void SelectionInsight::showSelection(NodeView * /*view*/) {
    double paneWidth = ImGui::GetWindowSize().x;

    std::vector<ed::NodeId> selectedNodes;
    selectedNodes.resize(ed::GetSelectedObjectCount());
    int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
    selectedNodes.resize(nodeCount);

//    if (nodeCount==0)
//        memset(m_filter,0,256);

    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(paneWidth, ImGui::GetTextLineHeight()),
            ImColor(100,200,100), ImGui::GetTextLineHeight() * 0.25f);

    ImGui::Spacing(); ImGui::SameLine();
    ImGui::TextUnformatted("Selection");

    for (auto it = selectedNodes.cbegin(); it != selectedNodes.cend(); ++it) {
        NodeActionGui * actiongui = (*it).AsPointer<NodeActionGui>();
        if (!actiongui) continue;
        auto *nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
        if (!nodegui) continue;

        auto node = nodegui->getNode().lock();
        if (!node) continue;

//        if (! nodegui->isInContext(view->getContextId())) continue;

//        if (!filter.empty()) {
//            auto match = to_lower(node->getName()).find(filter);
//            if (match == std::string::npos) continue;
//        }

//        ImGui::Separator();
        ImGui::PushID(node.get());

        if (ImGui::TreeNodeEx("%s",ImGuiTreeNodeFlags_DefaultOpen,node->getName().c_str())) {
            for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
                auto params = *it;






                ImGui::PushID(params.get());

                ImGui::BeginChild("##WindodgetChild",ImVec2(0,0),ImGuiChildFlags_AutoResizeY|ImGuiChildFlags_Border);
                ImGui::Text("%s",params->getName().c_str());


                WidgetData::SPtr widget = params->internalData().get<WidgetData>();
                if (widget==NULL) {
                    widget = WidgetFactory::getFactory()->create(*it);
                    if (widget != NULL) params->internalData().set<WidgetData>(widget);
                }

                if (widget != NULL) {
                    ImGui::SameLine();
//                    ImGui::SetCursorPosX(x);
                    bool isInput = params->hasFlag(core::BaseParameter::EXPORT_IN);
                    bool isOutput = params->hasFlag(core::BaseParameter::EXPORT_OUT);

                    if (ImGui::Checkbox("##INPUT",&isInput)) {
                        if (isInput) params->addFlag(core::BaseParameter::EXPORT_IN);
                        else params->delFlag(core::BaseParameter::EXPORT_IN);
                    }

                    ImGui::SameLine();
                    if (ImGui::Checkbox("##OUTPUT",&isOutput)) {
                        if (isOutput) params->addFlag(core::BaseParameter::EXPORT_OUT);
                        else params->delFlag(core::BaseParameter::EXPORT_OUT);
                    }

                    ImGui::SameLine();
                    if (ImGui::Button("[]")) {
                        visual::MainWindow::getActiveWindow()->addPopupWidget(widget);
                    }


                    ImGui::Separator();
                    widget->draw_widget(paneWidth-50,0);
                }

                ImGui::EndChild();
                ImGui::PopID();
            }


            ImGui::TreePop();
        }
        ImGui::PopID();



//        if (ImGui::TreeNode(node->getName().c_str())) {
////            auto w = ActionMenuFactory::draw_as_tree(nodegui->getNode());
////            if (w) m_widget = w;
//            ImGui::TreePop();
//        }
    }
}

//void SelectionInsight::showWidget(visual::MainWindow * mw) {
//    float x = ImGui::GetContentRegionAvail().x-40;

//    if (!m_widget->isValid()) {
//        m_widget = NULL;
//        return;
//    }

//    ImGui::Text("%s",m_widget->getPathName().c_str());

//    ImGui::SameLine();
//    ImGui::SetCursorPosX(x);
//    if (ImGui::Button("[]")) {
//        mw->addPopupWidget(m_widget);
//        m_widget = NULL;
//        return;
//    }
//    ImGui::SameLine();
//    if (ImGui::Button("x")) {
//        m_widget = NULL;
//        return;
//    }


//    ImGui::Separator();
//    m_widget->draw_widget(ImGui::GetContentRegionAvail().x-5,ImGui::GetContentRegionAvail().y);

////    std::vector<ed::NodeId> selectedNodes;
////    selectedNodes.resize(ed::GetSelectedObjectCount());
////    int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
////    selectedNodes.resize(nodeCount);
////    for (auto it = selectedNodes.cbegin(); it != selectedNodes.cend(); ++it) {
////        BaseNodeGui * nodegui = (*it).AsPointer<BaseNodeGui>();
////        if (!nodegui) continue;
////        if (nodegui->getNode().lock().get() == m_selected_element->getOwnerNode()) return; // the node is still selected
////    }

////    m_selected_element = NULL;
//}

}
