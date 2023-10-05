#include <assist/core/visual/SelectionInsight.h>
#include <assist/core/visual/custom_gui/CustomGUIFactory.h>

namespace assist::visual {

SelectionInsight::SelectionInsight(NodeView *)
: m_height_selection(400)
, m_bottom_height_selection(0)
, m_widget_node(core::BaseNode::WPtr())
, m_widget_draw(NULL)
{}

void SelectionInsight::draw(NodeView *) {
//		double paneWidth = ImGui::GetWindowSize().x;

//    Splitter("##CID_Splitter", false, 4.0f, &m_height_cid, &m_bottom_height_cid, 50.0f, 50.0f);
//    m_bottom_height_cid=ImGui::GetContentRegionAvail().y - m_height_cid;

    auto node = m_widget_node.lock();
    if (node) {
        Splitter("##Selection_Splitter", false, 4.0f, &m_height_selection, &m_bottom_height_selection, 200.0f, 100.0f);
        m_bottom_height_selection=ImGui::GetContentRegionAvail().y - m_height_selection - 10;

        ImGui::BeginChild("SelectionInsight", ImVec2(0, m_height_selection),true);
            showSelection();
        ImGui::EndChild();

        ImGui::BeginChild("WidgetInsight", ImVec2(0, m_bottom_height_selection),true);
            showWidget();
        ImGui::EndChild();

    } else {
        ImGui::BeginChild("SelectionInsight", ImVec2(0, 0),true);
            showSelection();
        ImGui::EndChild();
    }
}

void SelectionInsight::showSelection() {
    double paneWidth = ImGui::GetWindowSize().x;
    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(paneWidth, ImGui::GetTextLineHeight()),
            ImColor(100,200,100), ImGui::GetTextLineHeight() * 0.25f);

    ImGui::Spacing(); ImGui::SameLine();
    ImGui::TextUnformatted("Selection");


    std::vector<ed::NodeId> selectedNodes;
    selectedNodes.resize(ed::GetSelectedObjectCount());
    int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
    selectedNodes.resize(nodeCount);

    for (auto it = selectedNodes.cbegin(); it != selectedNodes.cend(); ++it) {
        BaseNodeGui * nodegui = (*it).AsPointer<BaseNodeGui>();
        if (!nodegui) continue;
        drawSelectedNode(nodegui->getNode(),m_widget_node,m_widget_draw);
    }

    if (! m_widget_draw) return;

    auto n = m_widget_node.lock();
    if (! n) {
        m_widget_node = core::BaseNode::WPtr();
        m_widget_draw = NULL;
        return;
    }


    for (auto it = selectedNodes.cbegin(); it != selectedNodes.cend(); ++it) {
        BaseNodeGui * nodegui = (*it).AsPointer<BaseNodeGui>();
        if (!nodegui) continue;
        if (nodegui->getNode().lock() == n) return; // the node is still selected
    }

    m_widget_node = core::BaseNode::WPtr();
    m_widget_draw = NULL;
}

void SelectionInsight::showWidget() {
    auto node = m_widget_node.lock();
    if (! node) return;

    std::string name = node->getName() + "::" + m_widget_draw->getName();
    ImGui::Text("%s",name.c_str());

    m_widget_draw->draw(ImGui::GetWindowSize().x,m_bottom_height_selection);
}

}
