#include <assist/visual/ParamEditor.h>
#include <assist/visual/NodeView.h>

namespace assist::visual {

ParamEditor::ParamEditor(NodeView * )
: m_showParamEditor(false)
, m_color(100,100,100,255)
{}

void ParamEditor::draw(NodeView *) {
    if(ImGui::Button("Params")) {
        m_showParamEditor = true;
//        m_select_context_id = m_context_id;
    }

    if (!m_showParamEditor) return;

    if (!ImGui::Begin("Param Editor", &m_showParamEditor))
    {
        ImGui::End();
        return;
    }

    std::vector<ed::NodeId> selectedNodes;
    selectedNodes.resize(ed::GetSelectedObjectCount());
    int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
    selectedNodes.resize(nodeCount);

    if (selectedNodes.size() == 1) {
        NodeActionGui * actiongui = selectedNodes[0].AsPointer<NodeActionGui>();
        if (actiongui) {
            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
            if (nodegui) {
                if (nodegui->isSetColor())
                    m_color=nodegui->getSetColor();
            }
        }
    }


    if (ImGui::ColorEdit4("Task Color", m_color.data())) {
        for(auto node: selectedNodes) {
            NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
            if (!actiongui) continue;
            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
            if (!nodegui) continue;

            nodegui->setColor(m_color);
        }
    }

    if (ImGui::Button("Apply Color")) {
        for(auto node: selectedNodes) {
            NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
            if (!actiongui) continue;
            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
            if (!nodegui) continue;

            nodegui->setColor(m_color);
        }
    }

    ImGui::SameLine();
    if (ImGui::Button("Clear Color")) {
        for(auto node: selectedNodes) {
            NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
            if (!actiongui) continue;
            BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
            if (!nodegui) continue;

            nodegui->clearColor();
        }
    }


    ImGui::Separator();

    for(auto node: selectedNodes) {
        NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
        if (!actiongui) continue;
        BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
        if (!nodegui) continue;

        auto basenode = nodegui->getNode().lock();
        if (!nodegui) continue;

        ImGui::Text("%s",basenode->getName().c_str());
    }

    ImGui::End();
}

}
