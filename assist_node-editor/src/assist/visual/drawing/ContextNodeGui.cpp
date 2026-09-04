#include "assist/core/type/Vec.h"
#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/visual/drawing/ExportedPins.h>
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
{}

void ContextNodeGui::draw(BaseNodeViewer* fw) {
    if (!NodeEditor::registerNodeId(getId(), "ContextNodeGui::draw"))
        return;

    m_was_double_clicked = false;

    Vec4f c = (fw->getGroupingGroup() == this) ? Vec4f(0, 1.0, 0, 0.9) : getColor(fw);
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));

    Vec2d const& position = p_position.getValue();
    Vec2d & size = p_size.beginEdit();

    ed::BeginNode(getId());

    ed::SetNodePosition(getId(), ImVec2(position[0],position[1]));

    ImVec2 posc = ImGui::GetCursorPos();
    
    m_header_size[0] = drawHeader(fw,size[0]);

    // A context has three visual layers: regular pins, exported pins, then
    // task pins.  Keeping those passes explicit prevents task pins collected
    // from the node itself from preceding its exported interface.
    double pinsWidth = 0;

    if (!isExpanded()) {
        // Exported data pins belong to the regular input/output columns.  They
        // are therefore laid out in the same pass, rather than appended as a
        // second block below the node's own data pins.
        pinsWidth = drawDataAndExportedPins(fw);
        pinsWidth = std::max(pinsWidth, drawPins(fw, true));
        m_header_size[1] = ImGui::GetCursorPosY() - posc.y + size_padding_y();
        size[0] = std::max(m_header_size[0], pinsWidth);
        size[1] = m_header_size[1];
    } else {
        pinsWidth = drawPins(fw, false);
        pinsWidth = std::max(pinsWidth, drawPins(fw, true));
        m_header_size[1] = ImGui::GetCursorPosY() - posc.y + size_padding_y();
        if (! ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            fit_size_to_childs(fw);
        }
        ImGui::Dummy(ImVec2(size[0]-size_padding_x(),0));
    }

    ImVec2 p0 = ImVec2(position[0],position[1]);
    ImVec2 sz(size[0],size[1]);
    ImVec2 p1 = p0 + sz;
    ImGui::GetWindowDrawList()->AddRectFilled(
                p0,p1,
                ImColor(c[0],c[1],c[2],0.2), ImGui::GetTextLineHeight() * 1.0,ImDrawFlags_RoundCornersAll);

    ed::EndNode();

    ed::PopStyleColor();

    // A pin is also geometrically inside its context node.  node-editor then
    // reports both as hovered; let the more specific pin tooltip win.
    if (ed::GetHoveredNode() == getId() && !ed::GetHoveredPin()) {
        fw->draw_tool_tip(m_node,[this](){
            ImGui::Text("Class: %s",core::helper::NameDecoder::decodeClassName(typeid(*m_node)).c_str());
            ImGui::Text("Template: %s",core::helper::NameDecoder::decodeTemplateName(typeid(*m_node)).c_str());
            ImGui::Text("Namespace: %s",core::helper::NameDecoder::decodeNamespaceName(typeid(*m_node)).c_str());
            ImGui::Separator();
            // ImGui::Text("%s",m_node->getDescription());
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 15.0f); // ~35 caractères
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(180, 180, 180, 255)); // gris
            ImGui::Text("%s", m_node->getDescription());
            drawAdditionalTooltip();
            ImGui::PopStyleColor();
            ImGui::PopTextWrapPos();
        });
    }

    if (isExpanded()) {
        drawExportedFakeNodes(fw);
        draw_nodes(fw, p_position.getValue() + Vec2d(0, m_header_size[1]));

        m_resize.draw_resize(fw->get_resizePadding(),p0,sz);
    }

    p_size.endEdit();

    auto p = ed::GetNodePosition(getId());
    m_absolute_position = Vec2d(p.x,p.y);
}

double ContextNodeGui::drawPins(BaseNodeViewer * fw, bool taskPins) {
    ImVec2 posc = ImGui::GetCursorPos();

    std::vector<NodePinGui*> pins;
    if (FrameNode* frameNode = NodeEditor::findResolvedNode(m_node)) {
        pins.reserve(frameNode->directPins.size());
        for (FramePin* pin : frameNode->directPins) {
            const bool isTask = pin->gui->getPinType() == NodePinGui::PIN_TASK;
            if (isTask == taskPins)
                pins.push_back(pin->gui);
        }
    }
    double new_w = NodeEditor::drawPins(
        fw, core::makeContainerIterable<NodePinGui>(pins), p_size.getValue()[0]);

    m_header_size[0] = std::max(m_header_size[0],new_w);
    m_header_size[1] += ImGui::GetCursorPosY() - posc.y;
    return new_w;
}


void ContextNodeGui::draw_nodes(BaseNodeViewer * fw, Vec2d offset) {
    auto z_group = ed::GetNodeZPosition(getId());

    FrameNode* frameNode = NodeEditor::findResolvedNode(m_node);
    if (!frameNode) return;
    for (FrameNode* child : frameNode->children) {
        if (!EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), child->domain)) continue;
        auto* gui = child->gui;

        ed::SetNodeZPosition(gui->getId(),z_group+1);

        auto c = this->getColor(fw);
        ed::PushStyleColor(ed::StyleColor_NodeBorder, ImVec4(c[0],c[1],c[2],255));
        ed::PushStyleVar(ed::StyleVar_NodeBorderWidth,3);
        gui->translate(offset);
        gui->draw(fw);
        gui->translate(-offset);
        ed::PopStyleColor();
        ed::PopStyleVar();
    }
}

double ContextNodeGui::drawDataAndExportedPins(BaseNodeViewer * fw) {
    float width = p_size.getValue()[0];
    FrameNode* frameNode = NodeEditor::findResolvedNode(m_node);
    if (!frameNode) return 0;

    std::vector<NodePinGui*> inouts;
    std::vector<NodePinGui*> inputs;
    std::vector<NodePinGui*> outputs;
    for (FramePin* record : frameNode->directPins) {
        NodePinGui* pin = record->gui;
        if (!pin || !pin->isVisible() || !NodeEditor::accepts(pin) ||
            pin->getPinType() == NodePinGui::PIN_TASK)
            continue;
        switch (pin->getPinType()) {
            case NodePinGui::PIN_INOUT: inouts.push_back(pin); break;
            case NodePinGui::PIN_INPUT: inputs.push_back(pin); break;
            case NodePinGui::PIN_OUTPUT: outputs.push_back(pin); break;
            case NodePinGui::PIN_TASK: break;
        }
    }

    float inoutWidth = 0;
    for (NodePinGui* pin : inouts)
        inoutWidth = std::max(inoutWidth, pin->draw(fw, width));

    float sz_in = 0;
    float sz_out = 0;
    const float columnsY = ImGui::GetCursorPosY();

    // Data inputs owned by the context, immediately followed in the same
    // column by inputs exported from its children.
    for (NodePinGui* pin : inputs)
        sz_in = std::max(sz_in, pin->draw(fw, width));
    for (FramePin* record : frameNode->contextInputs) {
        if (record->multiplexMember || !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), record->domain)) continue;
        auto* pin = record->externalGui;
        if (pin) {
            sz_in = std::max(sz_in,pin->draw_grouped(fw,0, true));
        }
    }
    const float inputBottom = ImGui::GetCursorPosY();

    ImGui::SetCursorPosY(columnsY);
    for (NodePinGui* pin : outputs)
        sz_out = std::max(sz_out, pin->draw(fw, width));
    for (FramePin* record : frameNode->contextOutputs) {
        if (record->multiplexMember || !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), record->domain)) continue;
        auto* pin = record->externalGui;
        if (pin) {
            sz_out = std::max(sz_out,pin->draw_grouped(fw,width, false));
        }
    }
    const float outputBottom = ImGui::GetCursorPosY();

    ImGui::SetCursorPosY(std::max(inputBottom, outputBottom));
    ImGui::Dummy(ImVec2(0,0));
    return std::max({static_cast<double>(inoutWidth),
                     static_cast<double>(sz_in + sz_out + 100.f)});
}

void ContextNodeGui::drawExportedFakeNodes(BaseNodeViewer* fw) {
    double width = p_size.getValue()[0];

    float x0 = p_position.getValue()[0] + size_padding_x(); // bord gauche du groupe
    float y0 = p_position.getValue()[1] + m_header_size[1] + 5; // juste sous le header

    
    FrameNode* frameNode = NodeEditor::findResolvedNode(m_node);
    if (!frameNode) return;
    {
        Vec2d pos = {x0, y0};
        constexpr float spacing_y = 25.0f; // espace vertical entre les nœuds

        for (FramePin* record : frameNode->contextInputs) {
            if (record->multiplexMember || !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), record->domain)) continue;
            auto* pin = record->externalGui;
            if (!pin) continue;
            pin->draw_expanded(fw, pos[0], pos[1]);
            pos[1] += spacing_y;
        }
    }

    {
        Vec2d pos = {x0+width-55, y0};
        constexpr float spacing_y = 25.0f; // espace vertical entre les nœuds

        for (FramePin* record : frameNode->contextOutputs) {
            if (record->multiplexMember || !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), record->domain)) continue;
            auto* pin = record->externalGui;
            if (!pin) continue;
            pin->draw_expanded(fw, pos[0], pos[1]);
            pos[1] += spacing_y;
        }
    }
}

void ContextNodeGui::draw_context_input_pin_icons(BaseNodeViewer * fw, ImVec2 pos)
{
    if (FrameNode* frameNode = NodeEditor::findResolvedNode(m_node))
        draw_context_pin_icons(fw, pos, frameNode->contextInputs);
}
void ContextNodeGui::draw_context_output_pin_icons(BaseNodeViewer * fw, ImVec2 pos)
{
    if (FrameNode* frameNode = NodeEditor::findResolvedNode(m_node))
        draw_context_pin_icons(fw, pos, frameNode->contextOutputs);
}

void ContextNodeGui::draw_context_input_pin_anchor(ImVec2 pos)
{
    pos += ImVec2{21.f, 11.f};
    if (FrameNode* frameNode = NodeEditor::findResolvedNode(m_node))
        draw_context_pin_anchor(pos, frameNode->contextInputs, ed::PinKind::Output);
}
void ContextNodeGui::draw_context_output_pin_anchor(ImVec2 pos)
{
    pos += ImVec2{5.f, 11.f};
    if (FrameNode* frameNode = NodeEditor::findResolvedNode(m_node))
        draw_context_pin_anchor(pos, frameNode->contextOutputs, ed::PinKind::Input);
}

void ContextNodeGui::draw_context_pin_icons(
    BaseNodeViewer* fw, ImVec2& pos, const std::vector<FramePin*>& pins) {
    constexpr float spacingY = 25.0f;
    for (FramePin* record : pins) {
        if (record->multiplexMember ||
            !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), record->domain))
            continue;
        auto* pin = record->externalGui;
        if (!pin) continue;

        ImGui::SetCursorScreenPos(pos);
        ImGui::PushID(pin);
        ImGui::BeginChild("", ImVec2(24.f, 24.f), ImGuiChildFlags_None, ImGuiWindowFlags_NoInputs);
        pin->drawIcon();
        ImGui::EndChild();
        ImGui::PopID();

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            fw->draw_tool_tip(m_node, [record, pin]() {
                ImGui::Text("%s", pin->getName());
                ImGui::SeparatorText("Connected outside this context");
                if (record->multiplexEndpoint) {
                    ImGui::TextUnformatted("External connection details are unavailable for multiplexed pins.");
                    return;
                }
                for (auto* outside : pin->getExternalSocket()->getConnectable()->connectedTo())
                    ImGui::Text("%s", outside->getName());
            });
        }
        pos.y += spacingY;
    }
}

void ContextNodeGui::draw_context_pin_anchor(
    ImVec2& pos, const std::vector<FramePin*>& pins, ed::PinKind pinKind) {
    constexpr float spacingY = 25.0f;
    for (FramePin* record : pins) {
        if (record->multiplexMember ||
            !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), record->domain))
            continue;
        auto* pin = record->externalGui;
        if (!pin) continue;

        if (!NodeEditor::registerNodeId(pin->getAnchorNodeId(), "context pin anchor")) {
            pos.y += spacingY;
            continue;
        }
        if (!NodeEditor::registerPinId(pin->getInternalSocket()->getId(), "context pin anchor")) {
            pos.y += spacingY;
            continue;
        }

        ed::PushStyleVar(ed::StyleVar_NodePadding, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.0f);
        ed::BeginNode(pin->getAnchorNodeId());
        ed::SetNodePosition(pin->getAnchorNodeId(), ed::ScreenToCanvas(pos));
        ed::BeginPin(pin->getInternalSocket()->getId(), pinKind);
        ImGui::Dummy({1, 1});
        ed::EndPin();
        ed::EndNode();
        ImGui::PopStyleVar();
        ed::PopStyleVar();
        pos.y += spacingY;
    }
}

void ContextNodeGui::fit_size_to_childs(BaseNodeViewer * /*fw*/) {
    if(getNodeContext()->getNodes().empty()) return;

    Vec2d & position = p_position.beginEdit();
    Vec2d & size = p_size.beginEdit();

    // min and max are expressed in the context's reference frame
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

    // disallow the context to shrink
    if(min_child[0] > 0)
        min_child[0] = 0;
    if(min_child[1] > 0)
        min_child[1] = 0;
    
    if(max_child[0] < size[0])
        max_child[0] = size[0];
    if(max_child[1] < size[1])
        max_child[1] = size[1];


    size = max_child - min_child;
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

    for (auto* gui : resolvedChildren()) {

        auto pos = gui->getPosition();
        auto sz = gui->getSize();

        min[0] = std::min(min[0], pos[0]);
        min[1] = std::min(min[1], pos[1]);
        max[0] = std::max(max[0], pos[0] + sz[0]);
        max[1] = std::max(max[1], pos[1] + sz[1]);
    }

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
    if(auto task = dynamic_cast<core::BaseLinkContainer*>(getNodeContext())) {
        for (auto link : task->getLinks()) {
            auto pin = NodeEditor::toPinGui(link);
            if (pin) res.add(pin->input_sockets());
        }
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
    if(auto task = dynamic_cast<core::BaseLinkContainer*>(getNodeContext())) {
        for (auto link : task->getLinks()) {
            auto pin = NodeEditor::toPinGui(link);
            if (pin) res.add(pin->output_sockets());
        }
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
    if(auto task = dynamic_cast<core::BaseLinkContainer*>(getNodeContext())) {
        for (auto link : task->getLinks()) {
            auto pin = NodeEditor::toPinGui(link);
            if(pin) pin->get_links(links);
        }
    }
}

} // namespace assist::visual
