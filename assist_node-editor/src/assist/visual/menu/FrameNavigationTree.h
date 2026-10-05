#pragma once

#include <functional>

#include <assist/visual/EditorFrameGraph.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/BaseNodeViewer.h>
#include <assist/visual/drawing/BaseNodeGui.h>

namespace assist::visual::menu {

// The navigation panel must follow the same presentation hierarchy as the
// canvas.  SOFA child nodes/objects are materialized as FrameNode children and
// are not necessarily core::BaseNodeContext children (external SOFA wrappers in
// particular deliberately do not inherit core::BaseNode).  Keeping this helper
// frame-based prevents the left tree from truncating those branches.
class FrameNavigationTree {
public:
    using Match = std::function<bool(BaseNodeGui*)>;

    static bool matches(FrameNode* frame, const Match& match)
    {
        if (!frame || !frame->gui)
            return false;
        if (match(frame->gui))
            return true;
        for (FrameNode* child : frame->children)
            if (matches(child, match))
                return true;
        return false;
    }

    template<class DrawRow>
    static void drawChildren(FrameNode* frame, const Match& match, DrawRow&& drawRow)
    {
        if (!frame)
            return;
        for (FrameNode* child : frame->children) {
            if (!child || !child->gui || !matches(child, match))
                continue;
            drawRow(child);
        }
    }

    static ed::NodeId displayId(FrameNode* frame)
    {
        if (!frame || !frame->gui)
            return ed::NodeId::Invalid;
        return frame->frameId ? frame->frameId : frame->gui->getId();
    }

    static void reveal(BaseNodeViewer* view, FrameNode* frame)
    {
        if (!view || !frame || !frame->gui)
            return;

        // Normal ASSIST nodes retain the richer reveal path (context/projection
        // switching). Presentation-only SOFA children may have no core::BaseNode
        // model at all, so navigate to their canvas id directly instead.
        if (frame->model) {
            view->revealNode(frame->model);
            return;
        }

        const ed::NodeId id = displayId(frame);
        if (!id)
            return;
        ed::ClearSelection();
        ed::SelectNode(id);
        ed::NavigateToSelection(false);
    }
};

} // namespace assist::visual::menu
