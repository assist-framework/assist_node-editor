#include "assist/core/type/Vec.h"
#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/visual/EditorFrameGraph.h>
#include <assist/visual/drawing/ExportedPins.h>
#include <assist/core/model/links/Interface.h>
#include <assist/core/model/nodes/GroupNode.h>
#include <limits>

namespace assist::visual {

std::vector<BaseNodeGui*> ContextNodeGui::resolvedChildren() const {
    std::vector<BaseNodeGui*> result;
    if (FrameNode* frameNode = NodeEditor::findResolvedNode(m_node)) {
        result.reserve(frameNode->children.size());
        for (FrameNode* child : frameNode->children)
            result.push_back(child->gui);
        return result;
    }
    for (auto* child : getNodeContext()->getNodes())
        if (auto* gui = NodeEditor::toGui(child)) result.push_back(gui);
    return result;
}

ContextNodeGui::ContextNodeGui(core::BaseNodeContext * node)
: m_ID(this)
, m_was_double_clicked(false)
, m_node(node)
, m_resize(this)
, p_minimum_size(_init(Vec2d{0, 0}, "minimum_size", "Minimum canvas size chosen by resizing this group."))
{
    // Contexts are previews by default and start folded. In particular a
    // Constraint block can contain a complete Schur/solver pipeline; opening
    // it eagerly made large mechanics scenes expensive before the user asked
    // to inspect that implementation detail.
    setLayout(FrameNodeLayout::TreeRoot);
}

void ContextNodeGui::buildFrame(FrameNode& frame) const {
    auto* self = const_cast<ContextNodeGui*>(this);
    frame.layout = getLayout();
    frame.contextCanvas = frame.layout == FrameNodeLayout::ChildCanvas;
    frame.expandable = true;
    frame.expanded = isExpanded();
    frame.setExpanded = [self](bool expanded) {
        if (auto* viewer = NodeEditor::getActiveViewer()) viewer->setExpanded(self, expanded);
        else if (expanded) self->expand(); else self->shrink();
    };
    frame.resolveColor = [self](BaseNodeViewer* view) { return self->getColor(view); };
    frame.fitChildren = [self](BaseNodeViewer* view) { self->fit_size_to_childs(view); };
    frame.drawContextResize = [self](BaseNodeViewer* view, ImVec2 position, ImVec2 size) {
        self->m_resize.draw_resize(view->get_resizePadding(), position, size);
    };
    frame.translatePersistent = [self](Vec2d offset) { self->translate(offset); };
    frame.beginDraw = [self]() { self->m_was_double_clicked = false; };
    frame.tooltipOwner = m_node;
    frame.title = m_node->getName();
    frame.subtitle = m_node->getClassName();
    frame.showCompactSubtitle = true;

    const bool boundaryOnlyTaskFlow = dynamic_cast<core::GroupNode*>(m_node) != nullptr;
    if (boundaryOnlyTaskFlow) {
        frame.restrictSignalSources = !frame.forceChildren;
        frame.taskProjectionShowsChildren = frame.forceChildren;
    }
    for (auto* parameter : m_node->getParams()) frame.addPin(parameter->toConnectable());
    // GroupNode::getConnectable() deliberately exposes the connectables behind
    // its proxies as part of the group's public connectivity surface.  Those
    // proxied interfaces still belong visually to the child node, though: the
    // group must draw only the proxy endpoint, never re-submit the child's
    // InterfaceNodePin with the same pin id.
    auto* contextOwner = dynamic_cast<core::BaseConnectableOwner*>(m_node);
    for (auto* connectable : m_node->getConnectable()) {
        auto* interface = dynamic_cast<core::BaseDataInterface*>(connectable);
        if (!interface || interface->getConnectableOwner() != contextOwner)
            continue;
        frame.addPin(interface, false, true);
    }
    // Context nodes inherit their link registry from BaseNode.
    for (auto* pin : m_node->getLinks()) frame.addPin(pin);
    for (auto* pin : m_node->getDataIn()) frame.addPin(pin);
    for (auto* pin : m_node->getDataOut()) frame.addPin(pin);
    if (auto* tasks = dynamic_cast<core::TaskContainer*>(m_node)) {
        for (auto* task : tasks->getTasks()) {
            frame.addPin(task);
            for (auto* input : task->get_inputs())
                if (auto* owner = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                    frame.addPin(owner, false);
            for (auto* output : task->getOutputSignals()) frame.addPin(output, false);
        }
    }
    for (auto* pin : m_node->inputProxies())
        if (auto* record = frame.addPin(pin, false)) {
            frame.contextInputs.push_back(record);
            if (boundaryOnlyTaskFlow) frame.signalSourcePins.push_back(record);
        }
    for (auto* pin : m_node->inputMultiplex())
        if (auto* record = frame.addPin(pin, false)) frame.contextInputs.push_back(record);
    for (auto* pin : m_node->outputProxies())
        if (auto* record = frame.addPin(pin, false)) {
            frame.contextOutputs.push_back(record);
            if (boundaryOnlyTaskFlow) frame.signalSourcePins.push_back(record);
        }
    for (auto* pin : m_node->outputMultiplex())
        if (auto* record = frame.addPin(pin, false)) frame.contextOutputs.push_back(record);
    frame.finalizePins();
}

void ContextNodeGui::fit_size_to_childs(BaseNodeViewer * /*fw*/) {
    if(getNodeContext()->getNodes().empty()) return;

    Vec2d & position = p_position.beginEdit();
    Vec2d & size = p_size.beginEdit();

    // min and max are expressed in the context's reference frame.  The child
    // bounding box uses the rendered node-editor extent, not only p_size: a
    // compact child can be intrinsically taller because of task rows/pins even
    // when its persisted size has never been initialized to that height.
    auto [min_child, max_child] = compute_child_bounding_box();

    // add padding around children
    min_child -= Vec2d{
        size_padding_x() + 40,
        15
    };
    max_child += Vec2d{
        size_padding_x() + 40,
        15 + m_header_size[1]
    };

    // The fitted size is recalculated from visible children on every frame.
    // p_size itself is the previous fit, not a user minimum: retaining it here
    // leaves a tall empty area after moving or collapsing a child.
    if(min_child[0] > 0)
        min_child[0] = 0;
    if(min_child[1] > 0)
        min_child[1] = 0;
    
    const Vec2d fitted = max_child - min_child;
    const Vec2d minimum = p_minimum_size.getValue();
    size = {std::max(fitted[0], minimum[0]),
            std::max(fitted[1], minimum[1])};
    position += min_child;
    // apply origin displacement to all children, so they stay at the same absolute position
    for(auto* gui : resolvedChildren()) {
        gui->translate(-min_child); 
    }

    if (size[0] < m_header_size[0]) size[0] = m_header_size[0];
    if (size[1] < m_header_size[1]) size[1] = m_header_size[1];

    p_position.endEdit();
    p_size.endEdit();
}

std::pair<Vec2d, Vec2d> ContextNodeGui::compute_child_bounding_box()
{
    if(getNodeContext()->getNodes().empty()) {
        return {Vec2d(0, 0), Vec2d(m_header_size.x(), m_header_size.y())};
    }

    Vec2d min = {
        std::numeric_limits<double>::infinity(),
        std::numeric_limits<double>::infinity()
    };
    Vec2d max = {
       -std::numeric_limits<double>::infinity(),
       -std::numeric_limits<double>::infinity()
    };

    const FrameNode* parentFrame = NodeEditor::findResolvedNode(m_node);
    bool hasVisibleChild = false;
    for (auto* gui : resolvedChildren()) {
        if (!gui) continue;

        if (!gui->p_visible.getValue()) continue;
        const FrameNode* child = nullptr;
        if (parentFrame)
            for (const FrameNode* candidate : parentFrame->children)
                if (candidate && candidate->gui == gui) {
                    child = candidate;
                    break;
                }
        if (child && child->detached) continue;
        if (child && !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), child->domain))
            continue;
        hasVisibleChild = true;

        const auto pos = gui->getPosition();
        auto sz = gui->getSize();

        // p_size may retain the expanded extent of a folded child. Fit to its
        // native rectangle in that case. An open child canvas or preview tree
        // paints beyond its native header, so include its saved full extent.
        const bool expandedTree = child &&
            (child->layout == FrameNodeLayout::TreeRoot ||
             child->layout == FrameNodeLayout::TreeBranch) &&
            child->expanded && child->childrenVisible(NodeEditor::getActiveProjection());
        const bool expandedCanvas = child && child->contextCanvas &&
            child->expanded && child->childrenVisible(NodeEditor::getActiveProjection());
        const bool useFullExtent = expandedCanvas || expandedTree;
        const ImVec2 rendered = ed::GetNodeSize(gui->getId());
        if (std::isfinite(rendered.x) && rendered.x > 0.0f)
            sz[0] = useFullExtent ? std::max(sz[0], static_cast<double>(rendered.x))
                                  : static_cast<double>(rendered.x);
        if (std::isfinite(rendered.y) && rendered.y > 0.0f)
            sz[1] = useFullExtent ? std::max(sz[1], static_cast<double>(rendered.y))
                                  : static_cast<double>(rendered.y);

        min[0] = std::min(min[0], pos[0]);
        min[1] = std::min(min[1], pos[1]);
        max[0] = std::max(max[0], pos[0] + sz[0]);
        max[1] = std::max(max[1], pos[1] + sz[1]);
    }

    if (!hasVisibleChild)
        return {Vec2d(0, 0), Vec2d(m_header_size.x(), m_header_size.y())};
    return {min, max};
}

void ContextNodeGui::resizeAction(BaseNodeViewer * fw) {
    Vec2d pos = get_absolute_position();
    Vec2d max_pos;
    Vec2d min_pos;

    if(!isExpanded()) {
        max_pos = pos + m_header_size;
        min_pos = pos + p_size.getValue() - m_header_size;

        doResizeAction(fw, min_pos, max_pos);
    } else {
        auto [min_child, max_child] = compute_child_bounding_box();
        min_child -= Vec2d{size_padding_x() + 40, 15};
        max_child += Vec2d{size_padding_x() + 40, 15};

        Vec2d size = max_child - min_child;
        size[1] += m_header_size[1];
        max_pos = pos + min_child + size;
        min_pos = pos + max_child - size;
        min_pos[1] += m_header_size[1];

        doResizeAction(fw, min_pos, max_pos);

        auto np = ed::GetNodePosition(m_ID);
        Vec2d new_pos = Vec2d{np.x, np.y};
        Vec2d displacement = new_pos - pos;

        for(auto* gui : resolvedChildren()) {
            gui->translate(-displacement);
        }
    }
}

void ContextNodeGui::doResizeAction(BaseNodeViewer * /*fw*/, Vec2d min_box, Vec2d max_box) {
    auto cur_pos = ed::GetNodePosition(m_ID);
    Vec2d & position = p_position.beginEdit();
    Vec2d & size = p_size.beginEdit();
    ImVec2 mouse_pos = ed::ScreenToCanvas(ImGui::GetMousePos());

    if (m_resize.m_resizing[0]) {
        float max_displacement = min_box[0] - cur_pos[0];
        float displacement = std::min(mouse_pos[0] - cur_pos[0], max_displacement);

        size[0] -= displacement;
        position[0] += displacement;

        for(auto* gui : resolvedChildren()) {
            gui->translate(Vec2d(-displacement,0));
        }
    }

    if (m_resize.m_resizing[1]) {
        float max_displacement = min_box[1] - cur_pos[1];
        float displacement = std::min(mouse_pos[1] - cur_pos[1], max_displacement);

        size[1] -= displacement;
        position[1] += displacement;

        for(auto* gui : resolvedChildren()) {
            gui->translate(Vec2d(0,-displacement));
        }
    }

    if (m_resize.m_resizing[2]) {
        float min_displacement = max_box[0] - (cur_pos[0] + size[0]);
        float displacement = std::max(mouse_pos[0] - (cur_pos[0] + (float)size[0]), min_displacement);

        size[0] += displacement;
    }

    if (m_resize.m_resizing[3]) {
        float min_displacement = max_box[1] - (cur_pos[1] + size[1]);
        float displacement = std::max(mouse_pos[1] - (cur_pos[1] + (float)size[1]), min_displacement);

        size[1] += displacement;
    }

    p_position.endEdit();
    p_size.endEdit();
    if (m_resize.m_resizing[0] || m_resize.m_resizing[1] ||
        m_resize.m_resizing[2] || m_resize.m_resizing[3])
        p_minimum_size.setValue(p_size.getValue());
}

Iterable<BaseSocket> ContextNodeGui::input_sockets() {
    auto res = core::makeMultiIterable<BaseSocket>();

    for (auto a : getNodeContext()->inputProxies()) {
        if (a->isMultiplex()) continue;
        auto pin = NodeEditor::toPinGui(a);
        if (pin) res.add(pin->input_sockets());
    }

    for (auto a : getNodeContext()->inputMultiplex()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) res.add(pin->input_sockets());
    }

    if(auto container = dynamic_cast<core::TaskContainer*>(getNodeContext())) {
        for(auto const& task : container->getTasks()) {
            auto pin = NodeEditor::toPinGui(task);
            if (pin) res.add(pin->input_sockets());
        }
    }
    for (auto link : getNodeContext()->getLinks()) {
        auto pin = NodeEditor::toPinGui(link);
        if (pin) res.add(pin->input_sockets());
    }

    return res;
}

Iterable<BaseSocket> ContextNodeGui::output_sockets() {
    auto res = core::makeMultiIterable<BaseSocket>();

    for (auto a : getNodeContext()->outputProxies()) {
        if (a->isMultiplex()) continue;
        auto pin = NodeEditor::toPinGui(a);
        if (pin) res.add(pin->output_sockets());
    }

    for (auto a : getNodeContext()->outputMultiplex()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) res.add(pin->output_sockets());
    }

    if(auto container = dynamic_cast<core::TaskContainer*>(getNodeContext())) {
        for(auto const& task : container->getTasks()) {
            auto pin = NodeEditor::toPinGui(task);
            if (pin) res.add(pin->output_sockets());
        }
    }
    for (auto link : getNodeContext()->getLinks()) {
        auto pin = NodeEditor::toPinGui(link);
        if (pin) res.add(pin->output_sockets());
    }

    return res;
}

Iterable<BaseSocket> ContextNodeGui::all_input_sockets() {
    auto res = core::makeMultiIterable<BaseSocket>();
    for (auto* gui : resolvedChildren()) {
        res.add(gui->input_sockets());
    }

    res.add(input_sockets());

    return res;
}

Iterable<BaseSocket> ContextNodeGui::all_output_sockets() {
    auto res = core::makeMultiIterable<BaseSocket>();
    for (auto* gui : resolvedChildren()) {
        res.add(gui->output_sockets());
    }

    res.add(output_sockets());

    return res;
}


void ContextNodeGui::get_links(std::unordered_set<LinkGui *> &links) {
    if (FrameNode* frameNode = NodeEditor::findResolvedNode(m_node)) {
        for (FramePin* pin : frameNode->directPins)
            pin->gui->get_links(links);
        for (FrameNode* child : frameNode->children)
            child->gui->get_links(links);
        // Descendant FrameNodes are intentionally absent for a folded context.
        // Walk only their persistent link registries: this retains the cheap
        // folded presentation while allowing external cables to terminate on
        // the public proxies of this context.
        if (frameNode->childrenPruned)
            for (auto* child : m_node->getNodes())
                if (auto* gui = NodeEditor::toGui(child)) gui->get_links(links);
        for (FramePin* pin : frameNode->contextInputs)
            pin->gui->get_links(links);
        for (FramePin* pin : frameNode->contextOutputs)
            pin->gui->get_links(links);
        return;
    }

    for (auto param : m_node->getParams()) {
        auto data_param = NodeEditor::toPinGui(param->toConnectable());
        if(!data_param) continue;
        data_param->get_links(links);
    }

    auto context = getNodeContext();    
    for (auto node : context->getNodes()) {
        auto gui = NodeEditor::toGui(node);
        gui->get_links(links);
    }

    for (auto a : context->inputProxies()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) pin->get_links(links);
    }

    for (auto a : context->outputProxies()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) pin->get_links(links);
    }

    for (auto a : context->inputMultiplex()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) pin->get_links(links);
    }

    for (auto a : context->outputMultiplex()) {
        auto pin = NodeEditor::toPinGui(a);
        if (pin) pin->get_links(links);
    }

    if(auto container = dynamic_cast<core::TaskContainer*>(getNodeContext())) {
        for(auto const& task : container->getTasks()) {
            auto pin = NodeEditor::toPinGui(task);
            if (pin) pin->get_links(links);
        }
    }
    for (auto link : getNodeContext()->getLinks()) {
        auto pin = NodeEditor::toPinGui(link);
        if (pin) pin->get_links(links);
    }
}

} // namespace assist::visual
