#include <assist/visual/drawing/BlockNodeGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/BlockPositionFactory.h>
#include <assist/visual/VisualFactory.h>
#include <assist/visual/drawing/ExportedPins.h>

namespace assist::visual {

void BlockNodeGui::drawTreeMenu(NodeView * ) {
    if(!m_node) return;
    TreeViewFactory::invoke(m_node);
}

void BlockNodeGui::deleteNode() {
    m_node->setContainerContext(NULL);
}


void BlockNodeGui::menuAction(NodeView * /*fw*/) {
    if(!m_node) return;
    if (ImGui::BeginPopup("Node Menu")) {
        ImGui::Text("%s", m_node->getName());
        ImGui::Separator();

        if(ImGui::Button("Edit")) {
            auto group = std::make_shared<core::GroupNode>();
            auto group_context = std::dynamic_pointer_cast<core::BaseNodeContext>(group);
            auto group_gui = dynamic_cast<GroupNodeGui*>(NodeEditor::toGui(group));
            auto parent_context = m_node->getContainerContext();
            
            group_gui->p_position.beginEdit() = p_position.getValue();
            group_gui->p_position.endEdit();
            group_gui->is_expanded = is_expanded;

            std::vector<core::BaseConnectable*> to_export_in;
            std::vector<core::BaseConnectable*> to_export_out;

            for(auto socket : this->input_sockets()) {
                auto pin = dynamic_cast<ProxyInputPin*>(socket->get_pin());
                if(!pin) continue;
                to_export_in.push_back(pin->get_proxy()->getConnectable());
            }
            for(auto socket : this->output_sockets()) {
                auto pin = dynamic_cast<ProxyOutputPin*>(socket->get_pin());
                if(!pin) continue;
                to_export_out.push_back(pin->get_proxy()->getConnectable());
            }

            auto range = m_node->getNodes();
            std::vector<core::BaseNode*> to_move(range.begin(), range.end());
            for(auto n : to_move)
                n->setContainerContext(group_context.get());

            parent_context->moveNode(group);
            group->setName(m_node->getName());

            for(auto c : to_export_in)
                c->exportInputToContext(group.get());
            for(auto c : to_export_out)
                c->exportOutputToContext(group.get());
            
            // ed::DeleteNode(m_ID); // TODO : Segfault I don't know why

            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}



void BlockNodeGui::doubleClickAction(NodeView * /*fw*/) {
// //    if (isExpanded()) group();
// //    else expand();
//     auto backend = core::Context::getRootContext()->internalData().get_or_create<visual::Backend>();
//     BaseWidget::SPtr widget(new WidgetNodeConfig(getNode()));
//     backend->getActiveWindow()->addPopupWidget(widget,getNode().lock()->getName());
}

Vec4f BlockNodeGui::getColor(NodeView * fw) {
    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) {
            return it->second;
        }
    }

    return fw->get_block_color();
}

BlockNodeGui * BlockNodeGui::can_group(ax::NodeEditor::NodeId id,  NodeView * fw) {
    if (getId() == id) return NULL;

    Vec2d position = p_position.getValue();
    Vec2d size = p_size.getValue();

    auto pos = ed::ScreenToCanvas(ImGui::GetMousePos());
    auto g_pos = ImVec2(position[0],position[1]);
    auto g_sz = ImVec2(size[0],size[1]);

    if (pos[0]<g_pos.x) return NULL;
    if (pos[0]>g_pos.x+g_sz.x) return NULL;
    if (pos[1]<g_pos.y) return NULL;
    if (pos[1]>g_pos.y+g_sz.y) return NULL;

    for (auto * c : getChilds()) {
        if (BlockNodeGui * g = dynamic_cast<BlockNodeGui*>(c)) {
            auto res = g->can_group(id,fw);
            if (res) return res;
        }
    }

    return this;
}


std::vector<BaseNodeGui *> BlockNodeGui::getChilds() {
    std::vector<BaseNodeGui *> res;

    for (auto n : m_node->getNodes()) {
        auto gui = NodeEditor::toGui(n);
        if (gui==NULL) continue;

        res.push_back(gui);
    }

    return res;
}

void BlockNodeGui::get_links(std::vector<LinkGui*> & links) {
    auto model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;
        gui->get_links(links);
    }
}

float BlockNodeGui::drawHeader(float size) {
    return doDrawHeader(size, getName(), m_node->getClassName().c_str());
}

}
