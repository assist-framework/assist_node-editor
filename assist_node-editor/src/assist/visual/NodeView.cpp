#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <cmath>
#include <limits>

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
        bool move_back_nodes = m_grouping_group->getGroup()->getNodes().empty();
        Vec2d move_back_displacement(std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity());

        for (auto n : selectedNodes) {
            if(auto gui = NodeEditor::toGui(n)) {
                auto new_relative_coord = m_grouping_group->get_absolute_position();
                
                Vec2d prev_relative_coord(0, 0); // I don't know why the headersize have to be accounted for, but else the node jumps when going to the root context
                if(auto prev_context = dynamic_cast<core::BaseNode*>(n->getContainerContext())) {
                    if(auto node = dynamic_cast<GeneralNodeGui*>(NodeEditor::toGui(prev_context))) // TODO : should BaseNodeGui contain a core::BaseNode ? 
                        prev_relative_coord = node->get_absolute_position();
                }

                gui->translate(prev_relative_coord - new_relative_coord);

                if(move_back_nodes) {
                    move_back_displacement[0] = std::min(move_back_displacement[0], gui->getPosition()[0]);
                    move_back_displacement[1] = std::min(move_back_displacement[1], gui->getPosition()[1]);
                }
            }

            n->setContainerContext(m_grouping_group->getGroup());
        }

        // Move nodes to the (0, 0) of the new context, instead of moving the context to the nodes position
        if(move_back_nodes) {
            move_back_displacement -= Vec2d{ m_grouping_group->size_padding_x() + 40, 15};
            for(auto n : selectedNodes) {
                if(auto gui = NodeEditor::toGui(n)) {
                    gui->translate(-move_back_displacement);
                }
            }
        }
    } else {
        for (auto n : selectedNodes) {
            if(auto gui = NodeEditor::toGui(n)) {
                Vec2d prev_relative_coord(0, 0);
                if(auto prev_context = dynamic_cast<core::BaseNode*>(n->getContainerContext())) {
                    if(auto node = dynamic_cast<GeneralNodeGui*>(NodeEditor::toGui(prev_context))) // TODO : should BaseNodeGui contain a core::BaseNode ? 
                        prev_relative_coord = node->get_absolute_position();
                }
                
                gui->translate(prev_relative_coord);
            }

            n->setContainerContext(core::Context::getRootContext());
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
