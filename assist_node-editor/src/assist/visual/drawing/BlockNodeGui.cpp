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
    // if (ImGui::BeginPopup("Node Menu")) {
    //     ImGui::Text("%s",m_node.lock()->getName().c_str());
    //     ImGui::Separator();

    //     ActionMenuFactory::draw_as_tree(m_node);

    //     ImGui::EndPopup();
    // }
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

    ContextParam const& node_param = p_params.getValue();

    auto pos = ed::ScreenToCanvas(ImGui::GetMousePos());
    auto g_pos = ImVec2(node_param.position[0],node_param.position[1]);
    auto g_sz = ImVec2(node_param.size[0],node_param.size[1]);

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
