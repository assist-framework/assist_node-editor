#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/GeneralNodeGui.h>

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

    std::set<core::BaseNode*> selectedNodes;
    for (unsigned i=0;i<selectedNodesId.size();i++) {
        NodeActionGui * act = selectedNodesId[i].AsPointer<NodeActionGui>();
        if (GeneralNodeGui* nodegui = dynamic_cast<GeneralNodeGui*>(act)) {
            // if (nodegui == m_grouping_group) continue;
            selectedNodes.insert(nodegui->getNode());
        }
    }

    if (m_grouping_group) {
        for (auto n : selectedNodes) {
            n->setContainerContext(m_grouping_group->getGroup());
        }
    } else {
        for (auto n : selectedNodes) {
            n->setContainerContext(core::Context::getRootContext());
        }
    }

    m_grouping_group=NULL;
}

int ContextInspectorInt = CustomGUIFactory::RegisterClass()
.add<NodeView>("NodeView");

}
