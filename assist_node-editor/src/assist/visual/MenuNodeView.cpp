#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/MenuNodeView.h>
#include <assist/visual/PanelTabBar.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/EditorFrameGraph.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/drawing/Links.h>
#include <assist/visual/drawing/Socket.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>

namespace assist::visual {
namespace {

struct HiddenGraphGhostState {
    std::unordered_map<NodePinGui*, FrameNode*> pinOwners;
    std::unordered_map<NodePinGui*, FramePin*> pinRecords;
    std::unordered_set<FrameNode*> ghostRoots;
    // Every presentation record hidden by a ghost root maps back to that root.
    // This is deliberately a presentation relation rather than model ownership:
    // SOFA object/node rows frequently live in FrameNode children without being
    // core::BaseNodeContext children.
    std::unordered_map<FrameNode*, FrameNode*> ghostRootFor;
};

thread_local std::array<std::unordered_map<std::uintptr_t, ImVec2>, 3> s_previousPinPivot;

std::size_t activeProjectionIndex()
{
    return static_cast<std::size_t>(NodeEditor::getActiveProjection());
}

void collectHiddenGraphGhostState(FrameNode* node, FrameNode* inheritedGhostRoot,
                                  HiddenGraphGhostState& state)
{
    if (!node)
        return;

    for (FramePin* pin : node->pins) {
        if (!pin || !pin->gui)
            continue;
        state.pinOwners[pin->gui] = node;
        state.pinRecords[pin->gui] = pin;
    }

    FrameNode* ghostRoot = inheritedGhostRoot;
    const bool hiddenHere = node->gui && !node->gui->p_visible.getValue();
    if (!ghostRoot && hiddenHere) {
        ghostRoot = node;
        state.ghostRoots.insert(node);
    }
    if (ghostRoot)
        state.ghostRootFor[node] = ghostRoot;

    for (FrameNode* child : node->children) {
        if (!child)
            continue;
        // A detached child is an independent canvas item. Hiding its former
        // parent must not drag it into the parent's ghost subtree; if the
        // detached child is itself hidden it will establish its own ghost root.
        collectHiddenGraphGhostState(child,
                                     (ghostRoot && child->detached) ? nullptr : ghostRoot,
                                     state);
    }
}

FrameNode* ownerOf(BaseSocket* socket, const HiddenGraphGhostState& state)
{
    if (!socket || !socket->get_pin())
        return nullptr;
    auto found = state.pinOwners.find(socket->get_pin());
    return found == state.pinOwners.end() ? nullptr : found->second;
}

FrameNode* ghostRootOf(FrameNode* frame, const HiddenGraphGhostState& state)
{
    if (!frame)
        return nullptr;
    auto found = state.ghostRootFor.find(frame);
    return found == state.ghostRootFor.end() ? nullptr : found->second;
}

bool socketAccepted(BaseSocket* socket, const HiddenGraphGhostState& state)
{
    if (!socket || !socket->getId() || !socket->get_pin() || !socket->isVisible())
        return false;
    if (!NodeEditor::accepts(socket->get_pin()))
        return false;

    auto found = state.pinRecords.find(socket->get_pin());
    return found == state.pinRecords.end()
        || EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), found->second->domain);
}

Vec2d ghostNodePosition(const FrameNode* frame)
{
    if (!frame || !frame->gui)
        return {};

    Vec2d position = frame->gui->p_position.getValue();
    if (frame->parent && frame->graph && frame->parent != frame->graph->contextNode()
        && frame->parent->gui) {
        if (frame->parent->contextCanvas && !frame->detached) {
            position += frame->parent->gui->get_absolute_position()
                        + Vec2d(0.0, frame->parent->gui->getHeaderSize()[1]);
        } else {
            const Vec2d cachedAbsolute = frame->gui->get_absolute_position();
            if (std::isfinite(cachedAbsolute[0]) && std::isfinite(cachedAbsolute[1])
                && (cachedAbsolute[0] != 0.0 || cachedAbsolute[1] != 0.0))
                position = cachedAbsolute;
        }
    }
    return position;
}

void cacheVisiblePinPivots(const HiddenGraphGhostState& state)
{
    auto& cache = s_previousPinPivot[activeProjectionIndex()];
    std::unordered_set<BaseSocket*> visited;

    for (const auto& [pinGui, frame] : state.pinOwners) {
        if (!pinGui || !frame || !frame->gui || !frame->gui->p_visible.getValue())
            continue;
        if (ghostRootOf(frame, state))
            continue;

        auto capture = [&](BaseSocket* socket) {
            if (!socket || !socket->getId() || !visited.insert(socket).second)
                return;
            ImVec2 pivot{};
            if (ed::GetPinPivot(socket->getId(), &pivot))
                cache[socket->getId().Get()] = pivot;
        };

        for (BaseSocket* socket : pinGui->input_sockets())
            capture(socket);
        for (BaseSocket* socket : pinGui->output_sockets())
            capture(socket);
    }
}

bool ghostSocketPosition(BaseSocket* socket, const HiddenGraphGhostState& state,
                         ImVec2& position)
{
    if (!socketAccepted(socket, state))
        return false;

    FrameNode* owner = ownerOf(socket, state);
    bool foundPivot = ed::GetPinPivot(socket->getId(), &position);
    if (!foundPivot) {
        const auto& cache = s_previousPinPivot[activeProjectionIndex()];
        auto cached = cache.find(socket->getId().Get());
        if (cached == cache.end())
            return false;
        position = cached->second;
    }

    // Child SOFA pins retain their last rendered absolute pivot. Apply the
    // hidden root's displacement to every descendant endpoint, not only to pins
    // owned directly by the root. This keeps the complete hidden tree wiring in
    // place while the descendant nodes themselves remain non-interactive.
    FrameNode* ghostRoot = ghostRootOf(owner, state);
    if (ghostRoot && ghostRoot->gui) {
        const ed::NodeId id = ghostRoot->frameId ? ghostRoot->frameId : ghostRoot->gui->getId();
        if (id) {
            const ImVec2 oldPosition = ed::GetNodePosition(id);
            const Vec2d newPosition = ghostNodePosition(ghostRoot);
            if (std::isfinite(oldPosition.x) && std::isfinite(oldPosition.y)) {
                position.x += static_cast<float>(newPosition[0]) - oldPosition.x;
                position.y += static_cast<float>(newPosition[1]) - oldPosition.y;
            }
        }
    }

    return true;
}

void drawHiddenGraphGhosts()
{
    EditorFrameGraph* graph = NodeEditor::getActiveFrameGraph();
    if (!graph)
        return;

    HiddenGraphGhostState state;
    for (FrameNode* root : graph->roots())
        collectHiddenGraphGhostState(root, nullptr, state);

    cacheVisiblePinPivots(state);
    if (state.ghostRoots.empty())
        return;

    const ImDrawList* canvasDrawList = ImGui::GetWindowDrawList();
    const ImVec2 clipMin = canvasDrawList->GetClipRectMin();
    const ImVec2 clipMax = canvasDrawList->GetClipRectMax();
    if (clipMax.x <= clipMin.x || clipMax.y <= clipMin.y)
        return;

    const float zoom = std::max(0.05f, ed::GetCurrentZoom());
    ImDrawList* drawList = ImGui::GetForegroundDrawList();
    drawList->PushClipRect(clipMin, clipMax, true);

    const ImU32 linkColor = ImGui::GetColorU32(ImVec4(0.76f, 0.76f, 0.76f, 0.13f));
    const float linkWidth = std::max(0.75f, 1.15f * zoom);

    // Keep hidden wiring purely visual. We deliberately do not submit LinkIds:
    // ghost links cannot be hovered, selected, disconnected or used for routing.
    for (LinkGui* link : graph->links()) {
        if (!link)
            continue;
        if (FrameLink* frameLink = graph->findLink(link);
            frameLink && !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(),
                                                     frameLink->domain))
            continue;

        BaseSocket* input = link->getInputSocket();
        BaseSocket* output = link->getOutputSocket();
        FrameNode* inputOwner = ownerOf(input, state);
        FrameNode* outputOwner = ownerOf(output, state);

        const bool touchesGhost = ghostRootOf(inputOwner, state)
                                  || ghostRootOf(outputOwner, state);
        if (!touchesGhost)
            continue;

        ImVec2 inputCanvas{}, outputCanvas{};
        if (!ghostSocketPosition(input, state, inputCanvas)
            || !ghostSocketPosition(output, state, outputCanvas))
            continue;

        const ImVec2 start = ed::CanvasToScreen(outputCanvas);
        const ImVec2 end = ed::CanvasToScreen(inputCanvas);
        const float tangent = std::max(28.0f * zoom, std::abs(end.x - start.x) * 0.42f);
        drawList->AddBezierCubic(
            start,
            ImVec2(start.x + tangent, start.y),
            ImVec2(end.x - tangent, end.y),
            end,
            linkColor,
            linkWidth);
    }

    const ImU32 pinFill = ImGui::GetColorU32(ImVec4(0.70f, 0.70f, 0.70f, 0.13f));
    const ImU32 pinBorder = ImGui::GetColorU32(ImVec4(0.84f, 0.84f, 0.84f, 0.24f));
    const float radius = std::max(2.0f, 4.0f * zoom);
    const float borderWidth = std::max(0.75f, 1.0f * zoom);
    std::unordered_set<BaseSocket*> drawnSockets;

    // Preserve the visible sockets from the complete hidden presentation tree.
    // The child rows/nodes themselves remain absent; only passive pin markers and
    // their ghost wiring survive. This is important for SOFA, where a component
    // can expose useful sockets through nested SofaNode/SofaObject FrameNodes.
    for (const auto& [frame, ghostRoot] : state.ghostRootFor) {
        if (!frame || !ghostRoot)
            continue;
        for (FramePin* pin : frame->pins) {
            if (!pin || !pin->gui
                || !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain))
                continue;

            auto drawSocket = [&](BaseSocket* socket) {
                if (!socket || !drawnSockets.insert(socket).second)
                    return;
                ImVec2 canvasPosition{};
                if (!ghostSocketPosition(socket, state, canvasPosition))
                    return;
                const ImVec2 screenPosition = ed::CanvasToScreen(canvasPosition);
                drawList->AddCircleFilled(screenPosition, radius, pinFill, 12);
                drawList->AddCircle(screenPosition, radius, pinBorder, 12, borderWidth);
            };

            for (BaseSocket* socket : pin->gui->input_sockets())
                drawSocket(socket);
            for (BaseSocket* socket : pin->gui->output_sockets())
                drawSocket(socket);
        }
    }

    drawList->PopClipRect();
}

} // namespace

static std::map<size_t,std::function<BaseMenuNodeEditor::SPtr()> > s_menu_creator;

int MenuNodeView::addMenu(size_t id, std::function<BaseMenuNodeEditor::SPtr()> f) {
    s_menu_creator[id] = f;
    return s_menu_creator.size();
}

void MenuNodeView::preDraw(BaseNodeViewer * v) {
//    m_contextSelection.showTabs(v);
    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        it->second->preDraw(v);
    }
}

void MenuNodeView::drawInNodeED(BaseNodeViewer * v) {
//    if (m_showGraphEdit)
//        m_nodeLayout.node_draw(v);
    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        it->second->drawInNodeED(v);
    }
}

void MenuNodeView::postDraw(BaseNodeViewer *v) {
//    m_node_insight.draw(v);
//    m_contextSelection.postDrawContextSelection(v);
    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        it->second->postDraw(v);
    }

    drawHiddenGraphGhosts();
}

void MenuNodeView::update() {
    //sync menu with factory
    for (auto it=s_menu_creator.cbegin();it!=s_menu_creator.cend();it++) {
        auto menu = m_menu.find(it->first);
        if (menu == m_menu.cend()) {
            auto menu = it->second();
            menu->m_menu = this;
            m_menu[it->first] = menu;
        }
    }
}

bool MenuNodeView::showMenu(BaseNodeViewer * v) {
    bool collapse = false;
    if (!beginPanelTabBar("NodeviewMenuBar", ImGuiTabBarFlags_Reorderable,
                         collapse, "Hide node editor controls")) return collapse;

    for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
        if (ImGui::BeginTabItem(it->second->name())) {
            it->second->draw(v);
            ImGui::EndTabItem();
        }
    }

    ImGui::EndTabBar();
    return collapse;
}



}
