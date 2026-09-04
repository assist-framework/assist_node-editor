#include <assist/visual/drawing/BlockNodeGui.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/drawing/ExportedPins.h>

namespace assist::visual {

void BlockNodeGui::drawTreeMenu(BaseNodeViewer * ) {
    if(!m_block) return;
    TreeViewFactory::invoke(m_block);
}

void BlockNodeGui::deleteNode() {
    m_block->setContainerContext(NULL);
}

void BlockNodeGui::menuAction(BaseNodeViewer * /*fw*/) {
    ImGui::Text("%s", m_block->getName());
    ImGui::Separator();

    if(ImGui::Button("Convert to editable group")) {
        auto group = std::make_shared<core::GroupNode>();
        m_block->getContainerContext()->moveNode(group);
        group->setName(m_block->getName());

        auto group_context = std::dynamic_pointer_cast<core::BaseNodeContext>(group);
        auto group_gui = NodeEditor::toGui<ContextNodeGui>(group);

        group_gui->p_position.setValue(p_position.getValue());
        group_gui->is_expanded.setValue(is_expanded.getValue());

        auto range = m_block->getNodes();
        std::vector<core::BaseNode*> to_move(range.begin(), range.end());
        group_context->moveNodes(to_move);
        
        ed::DeleteNode((ed::NodeId)this);

        ImGui::CloseCurrentPopup();
    }
}


Vec4f BlockNodeGui::getColor(BaseNodeViewer * fw) {
    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) {
            return it->second;
        }
    }

    return fw->get_block_color();
}

}
