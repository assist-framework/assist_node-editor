#include <assist/visual/drawing/BlockNodeGui.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/drawing/ExportedPins.h>

namespace assist::visual {

void BlockNodeGui::buildFrame(FrameNode& frame) const {
    ContextNodeGui::buildFrame(frame);
    for (core::BaseNode* child : m_block->getNodes()) {
        auto* container = dynamic_cast<core::TaskContainer*>(child);
        if (!container) continue;
        for (core::BaseLocalTask* task : container->getTasks()) {
            frame.tooltipLines.push_back(std::string(task->getName()) + " - executions: "
                                         + std::to_string(task->getNbExec()));
            if (const char* help = task->getHelp(); help && *help)
                frame.tooltipLines.emplace_back(help);
            if (auto* signals = dynamic_cast<core::SignalContainer*>(task))
                frame.tooltipSignals.push_back(signals);
        }
    }
}

void BlockNodeGui::drawTreeMenu(BaseNodeViewer * ) {
    if(!m_block) return;
    TreeViewFactory::invoke(m_block);
    // ImGui::Separator();
    // for (auto p : getParams()) {
    //     draw_tree_param(p);
    // }
}

void BlockNodeGui::deleteNode() {
    m_block->setContainerContext(NULL);
}

void BlockNodeGui::menuAction(BaseNodeViewer * /*fw*/) {
    ImGui::Text("%s", m_block->getName());
    ImGui::Separator();

    if (ImGui::TreeNodeEx("Parameters", ImGuiTreeNodeFlags_DefaultOpen)) {
        for (core::BaseParams* parameter : m_block->getParams()) {
            NodePinGui* pin = NodeEditor::toPinGui(parameter->toConnectable());
            if (!pin) continue;

            ImGui::PushID(parameter);
            bool visible = pin->isVisible();
            if (ImGui::Checkbox(parameter->getName(), &visible))
                pin->setVisible(visible);
            ImGui::PopID();
        }
        ImGui::TreePop();
    }

   if(ImGui::Button("Convert to editable group")) {
       auto group = std::make_shared<core::GroupNode>();
       m_block->getContainerContext()->moveNode(group);
       group->setName(m_block->getName());

       auto group_context = std::dynamic_pointer_cast<core::BaseNodeContext>(group);
       auto group_gui = NodeEditor::toGui<ContextNodeGui>(group);

       group_gui->p_position.setValue(p_position.getValue());
       group_gui->is_expanded.setValue(is_expanded.getValue());

       std::vector<core::BaseNode*> to_move;
       for (auto* node : m_block->getNodes())
           to_move.push_back(node);
       group_context->moveNodes(to_move);
        
       ed::DeleteNode((ed::NodeId)this);

       ImGui::CloseCurrentPopup();
   }
}


Vec4f BlockNodeGui::getColor(BaseNodeViewer * fw) {
    if (!getTag().empty()) {
        auto node_editor = core::RootContext::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) {
            return it->second;
        }
    }

    return categoryColor(m_block, typeid(core::BlockNode), fw->get_block_color());
}

}
