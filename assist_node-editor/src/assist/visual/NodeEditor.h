#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/core/model/Context.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/UpdateLayout.h>
#include <assist/visual/EditorFrameGraph.h>

namespace assist::visual {

class ContextNodeGui;

class NodeEditor : public core::InternalData {
    friend class NodeView;
public:

    typedef std::shared_ptr<NodeEditor> SPtr;

    static void setActiveFrameGraph(EditorFrameGraph* graph);
    static EditorFrameGraph* getActiveFrameGraph();
    static void setActiveViewer(BaseNodeViewer* viewer);
    static BaseNodeViewer* getActiveViewer();
    static void setActiveProjection(GraphProjection projection);
    static GraphProjection getActiveProjection();
    static BaseNodeGui* findResolvedGui(core::BaseNode* node);
    static NodePinGui* findResolvedPin(core::InternalDataOwner* owner);
    static FrameNode* findResolvedNode(core::BaseNode* node);
    static bool accepts(NodePinGui* pin);

    static NodeEditor * & getContext() {
        static NodeEditor * editor = NULL;
        if (editor == NULL) {
            editor = new NodeEditor();
            UpdateLayout::initialize_missing_layout(core::RootContext::getRootContext());
            core::RootContext::getRootContext()->internalData().set<NodeEditor>(editor); //place in internal_data ==> callback for load
        }
        return editor;
    }

    ~NodeEditor() override {
        getContext() = NULL;
    }

    template<class T = BaseNodeGui>
    static inline T * toGui(core::BaseNode * node) {
        if (node == NULL) return NULL;

        if (BaseNodeGui* resolved = findResolvedGui(node))
            return dynamic_cast<T*>(resolved);

        BaseNodeGui * nodegui = node->internalData().get<BaseNodeGui>();
        if (nodegui) return dynamic_cast<T*>(nodegui);

        auto gui = NodeGuiFactory::invoke(node);
        if (!gui) return NULL;

        node->internalData().set<BaseNodeGui>(gui);

        return dynamic_cast<T*>(gui);
    }

    template<class T = BaseNodeGui>
    static inline T * toGui(std::shared_ptr<core::BaseNode> node) {
        return toGui<T>(node.get());
    }

    template<class T = NodePinGui>
    static inline T * toPinGui(core::InternalDataOwner * n) {
        if (n == NULL) return NULL;

        if (NodePinGui* resolved = findResolvedPin(n))
            return dynamic_cast<T*>(resolved);

        NodePinGui * pingui = n->internalData().get<NodePinGui>();
        if (pingui) return dynamic_cast<T*>(pingui);

        auto pin = PinFactory::invoke(n);
        if (! pin) return NULL;

        n->internalData().set<NodePinGui>(pin);
        return dynamic_cast<T*>(pin);
    }

    template<class T = NodePinGui>
    static inline T * toPinGui(std::shared_ptr<core::InternalDataOwner> n) {
        return toPinGui<T>(n.get());
    }

    const std::map<std::string,Vec4f> & getTagColors() { return m_tag_color; }

    void clearTagColors(const std::string & tag) { m_tag_color.erase(tag); }

    void setTagColors(const std::string & tag,const Vec4f c) { m_tag_color[tag] = c; }

    void clear() {
        m_tag_color.clear();
    }

    std::unordered_set<LinkGui * > & getLinks() { return m_links; }

    static void update_layout(core::ContainerContext * ctx,int iterations = 8) { UpdateLayout::update_layout(ctx,iterations); }

    // Resolve the topmost visible ASSIST node under the mouse from the local
    // presentation only. Expanded ChildCanvas bodies already expose compact
    // backend hit bounds, so this naturally keeps their transparent body out of
    // the candidate set while still finding ordinary nodes hidden by a link.
    static FrameNode* localNodeUnderMouse() {
        EditorFrameGraph* graph = getActiveFrameGraph();
        if (!graph)
            return nullptr;

        const GraphProjection projection = getActiveProjection();
        const ImVec2 mouse = ed::ScreenToCanvas(ImGui::GetMousePos());
        FrameNode* best = nullptr;
        float bestZ = 0.0f;

        std::vector<FrameNode*> pending;
        pending.reserve(graph->roots().size());
        for (FrameNode* root : graph->roots())
            if (root) pending.push_back(root);

        while (!pending.empty()) {
            FrameNode* frame = pending.back();
            pending.pop_back();
            if (!frame)
                continue;

            const bool accepted = EditorFrameGraph::accepts(projection, frame->domain);
            if (accepted && frame->gui && frame->gui->p_visible.getValue()) {
                const ed::NodeId id = frame->frameId ? frame->frameId : frame->gui->getId();
                if (id) {
                    const ImVec2 pos = ed::GetNodePosition(id);
                    const ImVec2 size = ed::GetNodeSize(id);
                    if (size.x > 0.0f && size.y > 0.0f
                        && mouse.x >= pos.x && mouse.x <= pos.x + size.x
                        && mouse.y >= pos.y && mouse.y <= pos.y + size.y) {
                        const float z = ed::GetNodeZPosition(id);
                        if (!best || z >= bestZ) {
                            best = frame;
                            bestZ = z;
                        }
                    }
                }
            }

            const bool showChildren = !frame->expandable || frame->expanded
                                      || projection == GraphProjection::TaskFlow;
            for (FrameNode* child : frame->children)
                if (child && (child->detached || showChildren))
                    pending.push_back(child);
        }

        return best;
    }

    // When a link wins native picking over a visible node, capture the complete
    // left-button gesture locally. Selection alone is too late: ProcessInteractions
    // has already chosen the link and therefore never creates a node DragAction.
    // This fallback moves the persistent ASSIST GUI directly and blocks only that
    // ambiguous gesture from reaching the backend link interaction.
    static void prepareLocalNodeDragBeforeInteractions() {
        struct DragState {
            BaseNodeGui* gui = nullptr;
            ed::NodeId id;
            ImVec2 lastMouse{0.0f, 0.0f};
            bool active = false;
        };
        static DragState drag;

        EditorFrameGraph* graph = getActiveFrameGraph();
        const ImGuiIO& io = ImGui::GetIO();

        if (drag.active) {
            if (!graph || !drag.gui || !graph->findNode(drag.gui)) {
                drag = {};
                return;
            }

            // Own the release frame as well so the underlying link cannot turn
            // the end of a node drag into a link click/selection.
            ed::BlockInteractionsForCurrentFrame();
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                drag = {};
                return;
            }

            const ImVec2 mouse = ed::ScreenToCanvas(ImGui::GetMousePos());
            const Vec2d displacement{
                static_cast<double>(mouse.x - drag.lastMouse.x),
                static_cast<double>(mouse.y - drag.lastMouse.y)
            };
            if (std::abs(displacement[0]) > 1e-6 || std::abs(displacement[1]) > 1e-6) {
                const ImVec2 before = ed::GetNodePosition(drag.id);
                drag.gui->dragAction(getActiveViewer(), displacement);
                ed::SetNodePosition(drag.id,
                                    ImVec2(before.x + static_cast<float>(displacement[0]),
                                           before.y + static_cast<float>(displacement[1])));
            }
            drag.lastMouse = mouse;
            ed::SelectNode(drag.id, false);
            return;
        }

        if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left) || io.KeyCtrl)
            return;
        if (ed::GetHoveredPin() || ed::GetHoveredNode())
            return;

        FrameNode* frame = localNodeUnderMouse();
        if (!frame || !frame->gui)
            return;

        const ed::NodeId id = frame->frameId ? frame->frameId : frame->gui->getId();
        if (!id)
            return;

        drag.gui = frame->gui;
        drag.id = id;
        drag.lastMouse = ed::ScreenToCanvas(ImGui::GetMousePos());
        drag.active = true;
        ed::SelectNode(id, false);
        ed::BlockInteractionsForCurrentFrame();
    }

    static void preferLocalNodeSelectionAfterInteractions() {
        const ImGuiIO& io = ImGui::GetIO();
        if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left) || io.KeyCtrl)
            return;
        if (ed::GetHoveredPin() || ed::GetHoveredNode())
            return;

        FrameNode* best = localNodeUnderMouse();
        if (!best || !best->gui)
            return;

        const ed::NodeId id = best->frameId ? best->frameId : best->gui->getId();
        if (id)
            ed::SelectNode(id, false);
    }

private:
    std::map<std::string,Vec4f> m_tag_color;
    std::unordered_set<LinkGui * > m_links;
};

}

// NodeView still spells the public backend call as ed::ProcessInteractions().
// Redirect that single token to a namespace-level wrapper instead of expanding
// a statement list in the middle of a qualified call. The wrapper is declared
// before the macro, so its native ProcessInteractions() invocation is untouched
// by preprocessing and cannot recurse through the policy macro.
namespace ax::NodeEditor {
inline void AssistProcessInteractions()
{
    ::assist::visual::NodeEditor::prepareLocalNodeDragBeforeInteractions();
    ProcessInteractions();
    ::assist::visual::NodeEditor::preferLocalNodeSelectionAfterInteractions();
}
}

#ifndef ASSIST_NODE_EDITOR_LOCAL_SELECTION_POLICY
#define ASSIST_NODE_EDITOR_LOCAL_SELECTION_POLICY
#define ProcessInteractions() AssistProcessInteractions()
#endif