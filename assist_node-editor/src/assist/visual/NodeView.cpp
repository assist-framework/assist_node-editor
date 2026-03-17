#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>

namespace assist::visual {

void NodeView::do_group_or_ungroup() {
    std::vector<ed::NodeId> selectedNodesId;
    selectedNodesId.resize(ed::GetSelectedObjectCount());
    int nodeCount = ed::GetSelectedNodes(selectedNodesId.data(), static_cast<int>(selectedNodesId.size()));
    selectedNodesId.resize(nodeCount);

    auto action = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(m_Editor)->GetCurrentAction();
    if (action != NULL) {
        if (ax::NodeEditor::Detail::DragAction * a = action->AsDrag()) {
            for (unsigned i=0;i<a->m_Objects.size();i++) {
                auto node = a->m_Objects[i]->AsNode();
                if (node) selectedNodesId.push_back(node->m_ID);
            }
        }
    }

    std::unordered_set<core::BaseNode*> selectedNodes;
    for (unsigned i=0;i<selectedNodesId.size();i++) {
        NodeActionGui * act = selectedNodesId[i].AsPointer<NodeActionGui>();
        if (GeneralNodeGui* nodegui = dynamic_cast<GeneralNodeGui*>(act)) {
            selectedNodes.insert(nodegui->getNode());
        } else if (GroupNodeGui * nodegui = dynamic_cast<GroupNodeGui*>(act)) {
            selectedNodes.insert(nodegui->getGroup());
        }
    }

    if (m_grouping_group) {
        for (auto n : selectedNodes) {
            n->setContainerContext(m_grouping_group->getGroup());
            if(auto gui = NodeEditor::toGui(n)) // grouped nodes' position are relative to context
                gui->translate(-m_grouping_group->p_params.getValue().position);
        }
    } else {
        for (auto n : selectedNodes) {
            n->setContainerContext(core::Context::getRootContext());
            if(auto gui = NodeEditor::toGui(n))
                gui->translate(m_grouping_group->p_params.getValue().position);
        }
    }

    m_grouping_group=NULL;
}

void NodeView::try_group_or_ungroup(ed::NodeId id) {
    for (auto & g : core::Context::getRootContext()->getGroups()) {
        GroupNodeGui * group_gui = NodeEditor::toGui<GroupNodeGui>(g);

        m_grouping_group = group_gui->can_group(id, this);
        if (m_grouping_group) return; //already find in childs of the group
    }
}


int ContextInspectorInt = CustomGUIFactory::RegisterClass()
.add<NodeView>("NodeView");

}
