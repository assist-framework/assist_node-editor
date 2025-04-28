#include <assist/visual/menu/TagEditor.h>
#include <assist/visual/NodeView.h>

namespace assist::visual::menu {

TagEditor::TagEditor()
: m_color(100,100,100,255)
{
    memset(m_buf,0,256);
}

void TagEditor::draw(NodeView *) {
    if (ImGui::InputText("Tag Name",m_buf,256,ImGuiInputTextFlags_EnterReturnsTrue)) {
        std::string tag(m_buf);
        auto editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        editor->setTagColors(tag,m_color);
    }


    ImGui::ColorEdit4("##TagColor", m_color.data());
    std::string tag(m_buf);

    if (ImGui::Button("Add Tag")) {
        auto editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        editor->setTagColors(tag,m_color);
    }

    ImGui::SameLine();

    std::vector<ed::NodeId> selectedNodes;
    selectedNodes.resize(ed::GetSelectedObjectCount());
    int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
    selectedNodes.resize(nodeCount);

    if (ImGui::Button("Clear Selection Tag")) {
        for(auto node: selectedNodes) {
            NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
            if (!actiongui) continue;
            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
            if (!nodegui) continue;

            nodegui->clearTag();
        }
    }


    ImGui::Separator();

    auto editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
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
            if (ImGui::Button("Add selection")) {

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
