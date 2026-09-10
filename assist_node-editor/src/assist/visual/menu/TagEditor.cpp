#include <assist/visual/menu/TagEditor.h>
#include <assist/visual/NodeEditor.h>

namespace assist::visual::menu {

TagEditor::TagEditor()
: m_color(100,100,100,255)
{}

void TagEditor::draw(BaseNodeViewer *) {
    if (ImGui::InputText("Tag name", &m_buf, ImGuiInputTextFlags_EnterReturnsTrue)) {
        auto editor = core::RootContext::getRootContext()->internalData().get_or_create<NodeEditor>();
        editor->setTagColors(m_buf,m_color);
    }


    ImGui::ColorEdit4("##TagColor", m_color.data());

    if (ImGui::Button("Create tag")) {
        auto editor = core::RootContext::getRootContext()->internalData().get_or_create<NodeEditor>();
        editor->setTagColors(m_buf,m_color);
    }

    ImGui::SameLine();

    std::vector<ed::NodeId> selectedNodes;
    selectedNodes.resize(ed::GetSelectedObjectCount());
    int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
    selectedNodes.resize(nodeCount);

    if (ImGui::Button("Remove tag from selection")) {
        for(auto node: selectedNodes) {
            NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
            if (!actiongui) continue;
            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
            if (!nodegui) continue;

            nodegui->clearTag();
        }
    }


    ImGui::Separator();

    auto editor = core::RootContext::getRootContext()->internalData().get_or_create<NodeEditor>();
    std::string toDelete;
    for (auto it=editor->getTagColors().cbegin();it!=editor->getTagColors().cend();it++) {
        Vec4f color = it->second;

        ImGui::PushID(it->first.c_str());

        if (ImGui::Button("X")) {
            toDelete = it->first;
        }


        ImGui::SameLine();
        if (ImGui::ColorEdit4(it->first.c_str(), color.data())) {
            editor->setTagColors(it->first,color);
        }


        std::vector<ed::NodeId> selectedNodes;
        selectedNodes.resize(ed::GetSelectedObjectCount());
        int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
        selectedNodes.resize(nodeCount);

        if (selectedNodes.size()) {
            ImGui::SameLine();
            if (ImGui::Button("Apply to selection")) {

                for(auto node: selectedNodes) {
                    NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                    if (!actiongui) continue;
                    BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                    if (!nodegui) continue;

                    nodegui->setTag(it->first);
                }
            }
        }

        ImGui::PopID();
    }

    if(!toDelete.empty())
        editor->clearTagColors(toDelete);
//    std::vector<ed::NodeId> selectedNodes;
//    selectedNodes.resize(ed::GetSelectedObjectCount());
//    int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
//    selectedNodes.resize(nodeCount);

//    if (selectedNodes.size() == 1) {
//        NodeActionGui * actiongui = selectedNodes[0].AsPointer<NodeActionGui>();
//        if (actiongui) {
//            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
//            if (nodegui) {
////                if (nodegui->isSetColor())
////                    m_color=nodegui->getSetColor();
//            }
//        }
//    }


//    if (ImGui::ColorEdit4("Task Color", m_color.data())) {
//        for(auto node: selectedNodes) {
//            NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
//            if (!actiongui) continue;
//            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
//            if (!nodegui) continue;

////            nodegui->setColor(m_color);
//        }
//    }

//    if (ImGui::Button("Apply Color")) {
//        for(auto node: selectedNodes) {
//            NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
//            if (!actiongui) continue;
//            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
//            if (!nodegui) continue;

////            nodegui->setColor(m_color);
//        }
//    }

//    ImGui::SameLine();
//    if (ImGui::Button("Clear Color")) {
//        for(auto node: selectedNodes) {
//            NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
//            if (!actiongui) continue;
//            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
//            if (!nodegui) continue;

////            nodegui->clearColor();
//        }
//    }


//    ImGui::Separator();

    //    for(auto node: selectedNodes) {
    //        NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
    //        if (!actiongui) continue;
    //        BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
    //        if (!nodegui) continue;

//        auto basenode = nodegui->getNode().lock();
//        if (!nodegui) continue;

//        ImGui::Text("%s",basenode->getName().c_str());
//    }
}

int selection_Menu = MenuNodeView::addMenu<TagEditor>();

}
