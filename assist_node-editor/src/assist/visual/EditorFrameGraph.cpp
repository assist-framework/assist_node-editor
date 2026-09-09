#include <assist/visual/EditorFrameGraph.h>

#include <assist/core/model/Context.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/ProxyLink.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/UpdateLayout.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/drawing/ExportedPins.h>
#include <assist/visual/drawing/Links.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/core/model/links/Interface.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <functional>
#include <cmath>
#include <algorithm>

namespace assist::visual {
namespace {

// Task rows are ImGui items but not imgui-node-editor pins. Remember when one
// has claimed the tooltip so a surrounding context does not overwrite it.
thread_local bool taskTooltipClaimed = false;

bool hasVisiblePins(const std::vector<FramePin*>& pins) {
    for (FramePin* pin : pins)
        if (pin && pin->gui && pin->gui->isVisible() && NodeEditor::accepts(pin->gui)) return true;
    return false;
}

bool isVisiblePin(const FramePin* pin) {
    return pin && pin->gui && pin->gui->isVisible()
        && NodeEditor::accepts(pin->gui)
        && EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain);
}

void drawSectionSeparator(float width) {
    ImGui::Spacing();
    const float boundedWidth = std::max(1.0f, width);
    const ImVec2 start = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddLine(
        start, start + ImVec2(boundedWidth, 0.0f),
        ImGui::GetColorU32(ImGuiCol_Separator), 1.0f);
    ImGui::Dummy(ImVec2(boundedWidth, 1.0f));
    ImGui::Spacing();
}

double stablePixel(double value) {
    return std::ceil(std::max(0.0, value));
}

float drawFrameHeader(const FrameNode& node, BaseNodeViewer* view, float width) {
    const ImVec2 origin = ImGui::GetCursorPos();

    // Ordinary header pins keep their historical left-aligned placement.
    // The interface pin is semantic and is anchored separately to the right.
    for (FramePin* pin : node.headerPins) {
        if (!pin || pin == node.interfacePin) continue;
        pin->draw(view, width);
    }
    ImGui::SetCursorPos(origin);

    // Interfaces represent the node boundary. Keep them consistently on the
    // right side of the header, as is already done by the SOFA tree renderer.
    if (node.interfacePin) {
        ImGui::SetCursorPosX(origin.x + width - PIN_ICON_SIZE);
        node.interfacePin->draw(view, width);
        ImGui::SetCursorPos(origin);
    }

    float extra = 0;
    if (node.expandable) {
        // The frame record is rebuilt and may move between mouse-down and
        // mouse-up. Use the persistent GUI address as the ImGui interaction
        // scope so a click survives reconstruction of the transient scene.
        ImGui::PushID(node.gui ? static_cast<const void*>(node.gui)
                               : static_cast<const void*>(&node));
        if (node.expanded) {
            if (ImGui::ArrowButton("##expanded", ImGuiDir_Down) && node.setExpanded)
                node.setExpanded(false);
        } else if (ImGui::ArrowButton("##expanded", ImGuiDir_Right)) {
            if (node.setExpanded) node.setExpanded(true);
        }
        ImGui::PopID();
        ImGui::SameLine();
        extra = PIN_ICON_SIZE;
    }
    // Labels belong to the resolved presentation. A NodeGui/plugin may replace
    // either value (for example with a class suffix) without changing draw().
    const char* name = node.title.c_str();
    const std::string& subname = node.subtitle;
    float nameWidth = ImGui::CalcTextSize(name).x;
    float subnameWidth = ImGui::CalcTextSize(subname.c_str()).x;
    float x = ImGui::GetCursorPosX();
    ImGui::SetCursorPosX(x + (width - extra - nameWidth) * 0.5f);
    ImGui::TextUnformatted(name);
    if (!subname.empty()) {
        ImGui::SetCursorPosX(x + (width - extra - subnameWidth) * 0.5f);
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextUnformatted(subname.c_str());
        ImGui::PopStyleColor();
    }
    return std::max(nameWidth, subnameWidth) + extra;
}

GraphDomain classifyNode(core::BaseNode* node) {
    GraphDomain domain = GraphDomain::None;
    if (dynamic_cast<core::BaseDataNode*>(node))
        domain |= GraphDomain::Data;
    if (dynamic_cast<core::TaskNode*>(node))
        domain |= GraphDomain::Task;
    if (dynamic_cast<core::BaseNodeContext*>(node))
        domain |= GraphDomain::Container;

    return domain;
}

GraphDomain classifyPin(core::InternalDataOwner* owner) {
    if (dynamic_cast<core::BaseLocalTask*>(owner) ||
        dynamic_cast<core::TaskInput_BaseConnectable*>(owner) ||
        dynamic_cast<core::BaseSignalOut*>(owner) ||
        dynamic_cast<core::BaseMultiplexorSignalInputAccessor*>(owner) ||
        dynamic_cast<core::BaseMultiplexorSignalOutputAccessor*>(owner))
        return GraphDomain::Task;
    if (auto* proxy = dynamic_cast<core::BaseProxy*>(owner))
        return classifyPin(proxy->getConnectable());
    return GraphDomain::Data;
}

template<class Iterable>
std::size_t iterableSize(Iterable&& iterable) {
    std::size_t result = 0;
    for ([[maybe_unused]] auto* value : iterable)
        ++result;
    return result;
}

void drawSignalActivity(core::SignalContainer* container) {
    if (!container) return;
    ImGui::SeparatorText("Signal activity");
    for (auto* signal : container->getSignals()) {
        ImGui::TextUnformatted(core::helper::NameDecoder::decodeFullName(signal->getSignalTypeInfo()).c_str());
        for (auto* requirement : signal->getInstalledRequirements())
            ImGui::Text(" - [R] %s : %s", requirement->getTask()->getName(),
                core::helper::NameDecoder::decodeFullName(typeid(*requirement)).c_str());
        for (auto* input : signal->getInstalledInputs())
            ImGui::Text(" - [I] %s : %s", input->getTask()->getName(),
                core::helper::NameDecoder::decodeFullName(typeid(*input)).c_str());
        for (auto* callback : signal->getInstalledCallbacks())
            ImGui::Text(" - [C] %s", core::helper::NameDecoder::decodeFullName(typeid(*callback)).c_str());
    }
}

void drawAllocatorDependencies(core::Allocator* allocator) {
    auto& map = core::Context::getRootContext()->getAllocatorMap();
    auto it = map.find(allocator);
    if (it == map.cend()) return;
    ImGui::Text("Tracked lifetime dependencies: %lu", it->second.size());
    for (auto dependency : it->second)
        ImGui::Text(" - %s", core::helper::NameDecoder::decodeFullName(typeid(*dependency.first)).c_str());
}

void drawConnectableInsight(BaseSocket* socket) {
    if (!socket) return;
    core::BaseConnectable* connectable = socket->getConnectable();
    if (!connectable) return;
    ImGui::TextUnformatted(core::helper::NameDecoder::decodeFullName(socket->getSocketTypeInfo()).c_str());
    if (auto* data = dynamic_cast<core::BaseDataSignal*>(connectable)) {
        ImGui::Text("Valid: %s", data->isValid() ? "yes" : "no");
        if (dynamic_cast<SocketData_Out*>(socket))
            ImGui::Text("Modifications: %ld", data->getNbModification());
    } else if (auto* input = dynamic_cast<core::BaseDataLinkIn*>(connectable)) {
        ImGui::Text("Valid: %s", input->isValid() ? "yes" : "no");
    } else if (auto* output = dynamic_cast<core::BaseDataLinkOut*>(connectable)) {
        ImGui::Text("Valid: %s", output->isValid() ? "yes" : "no");
    }
    ImGui::Separator();
    const char* help = connectable->getHelp();
    if (help && *help) ImGui::TextWrapped("%s", help);
    ImGui::Separator();
    drawSignalActivity(dynamic_cast<core::SignalContainer*>(connectable));
    ImGui::Separator();
    drawAllocatorDependencies(dynamic_cast<core::Allocator*>(connectable));
    if (auto* input = dynamic_cast<core::TaskInput_BaseConnectable*>(connectable)) {
        ImGui::Separator();
        ImGui::TextUnformatted(input->toString().c_str());
    }
}

} // namespace

float FrameNode::drawHeaderText(float width, const char* name, const char* subtitle, const FrameNode* options) {
    // Header rendering is shared by regular nodes and tree entries. The
    // expandable button is deliberately handled here so plugins only provide
    // state and labels; they never need to reproduce header geometry.
    float extra = 0.f;
    if (options && options->expandable) {
        ImGui::PushID(options->gui ? static_cast<const void*>(options->gui)
                                   : static_cast<const void*>(options));
        if (options->expanded) {
            if (ImGui::ArrowButton("##expanded", ImGuiDir_Down) && options->setExpanded)
                options->setExpanded(false);
        } else if (ImGui::ArrowButton("##expanded", ImGuiDir_Right)) {
            if (options->setExpanded) options->setExpanded(true);
        }
        ImGui::PopID();
        ImGui::SameLine();
        extra = PIN_ICON_SIZE;
    }
    const float nameWidth = ImGui::CalcTextSize(name ? name : "").x;
    const float subtitleWidth = subtitle ? ImGui::CalcTextSize(subtitle).x : 0.f;
    const float x = ImGui::GetCursorPosX();
    ImGui::SetCursorPosX(x + (width - extra - nameWidth) * 0.5f);
    ImGui::TextUnformatted(name ? name : "");
    if (subtitle && *subtitle) {
        ImGui::SetCursorPosX(x + (width - extra - subtitleWidth) * 0.5f);
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextUnformatted(subtitle);
        ImGui::PopStyleColor();
    }
    return std::max(nameWidth, subtitleWidth) + extra;
}

float FramePin::draw(BaseNodeViewer* view, unsigned width) const {
    // FramePinLayout is a compact rendering recipe produced by NodePinGui.
    // Each branch below owns both label placement and socket submission so the
    // two cannot accidentally be drawn with different visibility/order rules.
    const ImVec2 textSize = ImGui::CalcTextSize(label.c_str());
    const float x = ImGui::GetCursorPosX();
    const float y = ImGui::GetCursorPosY();
    switch (layout) {
    case FramePinLayout::Interface:
        drawSocket(view, outputSocket);
        return PIN_ICON_SIZE;
    case FramePinLayout::BareInOut:
        drawSocket(view, inputSocket);
        ImGui::SameLine(0);
        ImGui::SetCursorPosX(x + width - PIN_ICON_SIZE - size_padding_x());
        drawSocket(view, outputSocket);
        return PIN_ICON_SIZE;
    case FramePinLayout::InOutLabel:
        drawSocket(view, inputSocket);
        ImGui::SetCursorPos(ImVec2(x + (width - textSize.x) * 0.5f,
                                  y + (PIN_ICON_SIZE - textSize.y) * 0.5f));
        ImGui::TextUnformatted(label.c_str());
        ImGui::SameLine(0);
        ImGui::SetCursorPos(ImVec2(x + width - PIN_ICON_SIZE - size_padding_x(), y));
        drawSocket(view, outputSocket);
        return textSize.x + PIN_ICON_SIZE;
    case FramePinLayout::InputLabel:
        drawSocket(view, inputSocket);
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (PIN_ICON_SIZE - textSize.y) * 0.5f);
        ImGui::TextUnformatted(label.c_str());
        return textSize.x + PIN_ICON_SIZE;
    case FramePinLayout::OutputLabel:
        ImGui::SetCursorPos(ImVec2(x - PIN_ICON_SIZE - size_padding_x() + width - textSize.x,
                                  y + (PIN_ICON_SIZE - textSize.y) * 0.5f));
        ImGui::TextUnformatted(label.c_str());
        ImGui::SetCursorPos(ImVec2(x - PIN_ICON_SIZE - size_padding_x() + width, y));
        drawSocket(view, outputSocket);
        return textSize.x + PIN_ICON_SIZE;
    case FramePinLayout::OutputOnly:
        ImGui::SetCursorPosX(x + width - PIN_ICON_SIZE - size_padding_x());
        drawSocket(view, outputSocket);
        return PIN_ICON_SIZE;
    case FramePinLayout::External: {
        const ImVec2 position = ImGui::GetCursorPos() +
            ImVec2(gui && gui->getPinType() == NodePinGui::PIN_OUTPUT ? width : 0, 0);
        ImGui::SetCursorPos(position);
        drawExternalIcon(externalGui);
        ImGui::SetCursorPos(position);
        if (gui && gui->getPinType() == NodePinGui::PIN_OUTPUT) {
            drawExportedSocket(externalGui->getInternalSocket(), externalGui->internal_PinSide());
            drawExternalTooltip(view, externalGui);
            ImGui::SetCursorPos(position + ImVec2(PIN_ICON_SIZE * 0.5f, 0));
            drawExportedSocket(externalGui->getExternalSocket(), externalGui->external_PinSide());
        } else {
            drawExportedSocket(externalGui->getExternalSocket(), externalGui->external_PinSide());
            drawExternalTooltip(view, externalGui);
            ImGui::SetCursorPos(position + ImVec2(PIN_ICON_SIZE * 0.5f, 0));
            drawExportedSocket(externalGui->getInternalSocket(), externalGui->internal_PinSide());
        }
        drawExternalTooltip(view, externalGui);
        return 40.f;
    }
    case FramePinLayout::Task: {
        if (!task) return 0.f;
        const float nameWidth = ImGui::CalcTextSize(label.c_str()).x;
        ImGui::PushID(task);
        bool selected = false;
        ImGui::SetCursorPosX(x + (width - nameWidth) * 0.5f);
        ImGui::Selectable("", &selected, 0, ImVec2(nameWidth, 0));
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            taskTooltipClaimed = true;
            view->draw_tool_tip(task, [task = task]() {
                ImGui::PushTextWrapPos(ImGui::GetFontSize() * 40.f);
                ImGui::Text("%s", core::helper::NameDecoder::decodeFullName(typeid(*task)).c_str());
                ImGui::Text("Executions: %ld", task->getNbExec());
                ImGui::Text("%s", task->getHelp());
                if (!task->isTaskValid()) { std::stringstream info; task->valididtyInfo(&info); ImGui::Text("Why this task is unavailable:\n%s", info.str().c_str()); }
                ImGui::Separator();
                if (auto* signals = dynamic_cast<core::SignalContainer*>(task)) drawSignalInsight(signals);
                ImGui::Text("Requirements:"); for (auto* value : task->get_requirements()) ImGui::Text(" - %s", value->toString().c_str());
                ImGui::Text("Inputs:"); for (auto* value : task->get_inputs()) ImGui::Text(" - %s", value->toString().c_str());
                ImGui::PopTextWrapPos();
            });
        }
        ImGui::SameLine();
        ImGui::SetCursorPosX(x + (width - nameWidth) * 0.5f);
        ImGui::TextColored(task->isTaskValid() ? ImVec4(0, 250, 0, 255) : ImVec4(250, 0, 0, 255), "%s", label.c_str());
        ImGui::PopID();
        const float childrenY = ImGui::GetCursorPosY();
        ImGui::Dummy(ImVec2(0, 0));
        float inputWidth = 0, outputWidth = 0;
        for (FramePin* child : taskInputs) inputWidth = std::max(inputWidth, child->draw(view, width));
        const float inputBottom = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(childrenY); ImGui::Dummy(ImVec2(0, 0));
        for (FramePin* child : taskOutputs) outputWidth = std::max(outputWidth, child->draw(view, width));
        ImGui::SetCursorPosY(std::max(inputBottom, ImGui::GetCursorPosY())); ImGui::Dummy(ImVec2(0, 0));
        return std::max(nameWidth, inputWidth + outputWidth) + 30;
    }
    case FramePinLayout::None:
        return 0.f;
    }
    return 0.f;
}

void FramePin::drawSocket(BaseNodeViewer* view, BaseSocket* socket) {
    // A socket may be explicitly visible or temporarily forced visible by a
    // connection. Test that resolved state before registering the pin ID.
    if (!socket || !socket->isVisible()) {
        ImGui::Dummy(ImVec2(0, 0));
        return;
    }
    // imgui-node-editor cannot safely receive the same pin ID twice during one
    // frame. The guard turns a model/configuration error into a skipped pin
    // instead of a frozen canvas.
    if (!NodeEditor::registerPinId(socket->getId(), "FramePin::drawSocket")) {
        ImGui::Dummy(ImVec2(0, 0));
        socket->finishFrame();
        return;
    }
    ed::BeginPin(socket->getId(), socket->type() == OUTPUT ? ed::PinKind::Output : ed::PinKind::Input);
    drawSocketIcon(*socket);
    ed::EndPin();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
        ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
        view->draw_tool_tip(socket->getConnectable(), [socket]() { drawSocketInsight(socket); });
    }
    socket->finishFrame();
}

void FramePin::drawSocketInsight(BaseSocket* socket) {
    // Exported pins are presentation proxies. Tooltips should describe their
    // real socket, otherwise users see proxy/multiplex implementation types.
    if (!socket) return;
    if (auto* pin = dynamic_cast<BaseExternalNodePin*>(socket->get_pin())) {
        if (BaseSocket* real = pin->realSocket(); real && real != socket) {
            drawConnectableInsight(real);
            return;
        }
    }
    drawConnectableInsight(socket);
}

void FramePin::drawSignalInsight(core::SignalContainer* container) {
    drawSignalActivity(container);
}

void FramePin::drawSocketMenu(BaseSocket* socket) {
    // Only writable data outputs currently expose an inline value editor.
    auto* output = dynamic_cast<SocketData_Out*>(socket);
    if (!output || !ImGui::BeginPopup("Pin Menu")) return;
    ImGui::TextUnformatted(output->getOwner()->getName());
    ImGui::Separator();
    if (auto* widget = get_widget(output->getOwner())) widget->draw();
    ImGui::EndPopup();
}

void FramePin::socketDoubleClick(BaseSocket* socket) {
    // Keep interaction dispatch here with socket rendering. NodePinGui remains
    // persistent state and does not process canvas gestures.
    auto* output = dynamic_cast<SocketData_Out*>(socket);
    auto* window = visual::MainWindow::getActiveWindow();
    if (!output || !window) return;
    core::BaseDataSignal* owner = output->getOwner();
    window->addPopupWidget([owner]() {
        if (auto* widget = get_widget(owner)) widget->draw();
        return true;
    }, owner->getName());
}

void FramePin::drawSocketIcon(const BaseSocket& socket) {
    // Icon color encodes activity/validity while shape and direction encode
    // the socket contract. This function assumes BeginPin is already active.
    if (!ImGui::IsRectVisible(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE))) {
        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
        return;
    }
    bool fill = true;
    int alpha = VALID_ALPHA;
    if (auto* value = dynamic_cast<const SocketData_InOut*>(&socket))
        fill = value->getOwner()->getLinked() != nullptr;
    else if (auto* value = dynamic_cast<const SocketData_In*>(&socket)) {
        fill = value->getOwner()->getLinked() != nullptr;
        alpha = value->getOwner()->isLocalValid() ? INVALID_ALPHA : VALID_ALPHA;
    } else if (auto* value = dynamic_cast<const SocketData_Out*>(&socket)) {
        fill = value->getOwner()->isValid();
        alpha = value->getOwner()->isLocalValid() ? VALID_ALPHA : INVALID_ALPHA;
    } else if (auto* value = dynamic_cast<const SocketLink_In*>(&socket)) {
        fill = value->getOwner()->isConnected();
        alpha = fill && value->getOwner()->getLinked()->isValid() ? VALID_ALPHA : INVALID_ALPHA;
    } else if (auto* value = dynamic_cast<const SocketLink_Out*>(&socket)) {
        fill = value->getOwner()->isConnected();
        alpha = fill && value->getOwner()->getLinked()->isValid() ? VALID_ALPHA : INVALID_ALPHA;
    }
    const ImColor color = type_to_color(socket.getSocketTypeInfo(), alpha);
    const ImVec2 cursor = ImGui::GetCursorScreenPos();
    const ImRect rect(cursor, cursor + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    ImDrawList* list = ImGui::GetWindowDrawList();
    const ImColor inner(32, 32, 32, alpha);
    switch (socket.iconKind()) {
    case SocketIconKind::CircleDiamond: PinIcon::drawCircleDiamand(list, rect, fill, color, socket.type(), inner); break;
    case SocketIconKind::Diamond: PinIcon::drawDiamond(list, rect, fill, color, socket.type(), inner); break;
    case SocketIconKind::Interface: PinIcon::drawInterface(list, rect, color); break;
    case SocketIconKind::Circle: PinIcon::drawCircle(list, rect, fill, color, socket.type(), inner); break;
    case SocketIconKind::Flow: PinIcon::drawFlow(list, rect, fill, color, socket.type(), inner); break;
    case SocketIconKind::Grid: PinIcon::drawGrid(list, rect, fill, color, socket.type(), inner); break;
    }
    ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
}

float FramePin::drawGrouped(BaseNodeViewer* view, float width, bool input) const {
    // Collapsed contexts interleave ordinary data pins and exported boundary
    // pins in two aligned columns. This variant draws one boundary entry.
    if (!externalGui) return 0.f;
    const ImVec2 textSize = ImGui::CalcTextSize(externalGui->getInternalSocket()->getName());
    const ImVec2 origin = ImGui::GetCursorPos();
    if (!input) {
        ImGui::SetCursorPos(origin + ImVec2(width - textSize.x - PIN_ICON_SIZE - size_padding_x(), 0.5f * textSize.y));
        ImGui::Text("%s", externalGui->getInternalSocket()->getName());
        ImGui::SameLine();
    }
    draw(view, 0);
    if (input) {
        ImGui::SameLine();
        ImGui::SetCursorPos(origin + ImVec2(PIN_ICON_SIZE, 0.5f * textSize.y));
        ImGui::Text("%s", externalGui->getInternalSocket()->getName());
    }
    return textSize.x + PIN_ICON_SIZE + size_padding_x();
}

void FramePin::drawExpanded(BaseNodeViewer* view, float x, float y) const {
    // Expanded contexts draw exported pins as overlay anchors around the child
    // area rather than as rows in the context header.
    if (!externalGui || !NodeEditor::registerNodeId(externalGui->getAnchorNodeId(), "FramePin::drawExpanded")) return;
    ed::PushStyleColor(ed::StyleColor_GroupBorder, ImColor(0, 0, 0, 0));
    ed::PushStyleColor(ed::StyleColor_GroupBg, ImColor(0, 0, 0, 0));
    ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 1);
    ed::PushStyleVar(ed::StyleVar_PinBorderWidth, 0);
    ed::PushStyleVar(ed::StyleVar_NodePadding, ImVec4(1, 1, 1, 1));
    ed::PushStyleVar(ed::StyleVar_NodeRounding, 3);
    ed::PushStyleVar(ed::StyleVar_PinBorderWidth, 0);
    ed::BeginNode(externalGui->getAnchorNodeId());
    ed::SetNodePosition(externalGui->getAnchorNodeId(), ImVec2(x, y));
    draw(view, 0);
    ed::EndNode();
    ed::PopStyleColor(2);
    ed::PopStyleVar(5);
}

void FramePin::drawExportedSocket(BaseSocket* socket, ed::PinKind kind) {
    // External pins own two sockets (inside/outside). Both IDs must be
    // submitted with the direction seen from the current context boundary.
    if (!socket || !NodeEditor::registerPinId(socket->getId(), "FramePin::drawExportedSocket")) return;
    ed::BeginPin(socket->getId(), kind);
    ImGui::Dummy(ImVec2(PIN_ICON_SIZE * 0.5f, PIN_ICON_SIZE));
    ed::EndPin();
}

void FramePin::drawExternalIcon(BaseExternalNodePin* pin) {
    if (!pin) return;
    if (pin->iconKind() == BaseExternalNodePin::IconKind::Proxy) {
        if (BaseSocket* socket = pin->realSocket()) drawSocketIcon(*socket);
        return;
    }
    const ImVec2 size(PIN_ICON_SIZE, PIN_ICON_SIZE);
    if (!ImGui::IsRectVisible(size)) return;
    const ImVec2 cursor = ImGui::GetCursorScreenPos();
    const ImRect rect(cursor, cursor + size);
    const ImColor color = type_to_color(pin->getOwnerType(), VALID_ALPHA);
    if (pin->iconKind() == BaseExternalNodePin::IconKind::MultiplexLink)
        PinIcon::drawMuxLink(ImGui::GetWindowDrawList(), rect, color, pin->external_type());
    else
        PinIcon::drawMuxSignal(ImGui::GetWindowDrawList(), rect, color, pin->external_type());
}

void FramePin::drawExternalTooltip(BaseNodeViewer* view, BaseExternalNodePin* pin) {
    // The icon is the hover target, but the diagnostic content is resolved
    // from the real socket by drawExternalInsight.
    if (!view || !pin || !ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) return;
    ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
    view->draw_tool_tip(pin->getConnectable(), [pin]() { drawExternalInsight(pin); });
}

void FramePin::drawExternalInsight(BaseExternalNodePin* pin) {
    if (!pin) return;
    ImGui::Text("%s : %s", pin->getName(),
        core::helper::NameDecoder::decodeFullName(pin->getOwnerType()).c_str());

    if (auto* proxy = dynamic_cast<ProxyInputPin*>(pin)) {
        auto* owner = proxy->get_proxy();
        ImGui::Text(" - %s:%s", owner->getConnectable()->getConnectableOwner()
            ->getContainerContext()->getName(), owner->getConnectable()->getName());
        return;
    }
    if (auto* proxy = dynamic_cast<ProxyOutputPin*>(pin)) {
        auto* owner = proxy->get_proxy();
        ImGui::Text(" - %s:%s", owner->getConnectable()->getConnectableOwner()
            ->getContainerContext()->getName(), owner->getConnectable()->getName());
        return;
    }

    core::BaseNodeContext* context = nullptr;
    const char* heading = nullptr;
    if (auto* mux = dynamic_cast<MultiplexLinkPinInput*>(pin)) {
        context = mux->getMultiplex()->getNodeContext(); heading = "Multiplexed inputs";
    } else if (auto* mux = dynamic_cast<MultiplexLinkPinOutput*>(pin)) {
        context = mux->getMultiplex()->getNodeContext(); heading = "Multiplexed outputs";
    } else if (auto* mux = dynamic_cast<MultiplexSignalPinInput*>(pin)) {
        context = mux->getMultiplex()->getNodeContext(); heading = "Multiplexed signal inputs";
    } else if (auto* mux = dynamic_cast<MultiplexSignalPinOutput*>(pin)) {
        context = mux->getMultiplex()->getNodeContext(); heading = "Multiplexed signal outputs";
    }
    core::BaseConnectable* connectable = pin->getConnectable();
    if (connectable && connectable->getHelp() && *connectable->getHelp())
        ImGui::TextWrapped("%s", connectable->getHelp());
    if (!context || !heading) return;
    ImGui::SeparatorText(heading);
    auto drawMembers = [pin](auto&& sockets) {
        for (BaseSocket* socket : sockets) {
            bool member = false;
            if (auto* mux = dynamic_cast<MultiplexLinkPinInput*>(pin)) member = mux->isMultiplexed(socket);
            else if (auto* mux = dynamic_cast<MultiplexLinkPinOutput*>(pin)) member = mux->isMultiplexed(socket);
            else if (auto* mux = dynamic_cast<MultiplexSignalPinInput*>(pin)) member = mux->isMultiplexed(socket);
            else if (auto* mux = dynamic_cast<MultiplexSignalPinOutput*>(pin)) member = mux->isMultiplexed(socket);
            if (!member) continue;
            ImGui::Text("%s::%s", socket->getConnectable()->getConnectableOwner()->getName(), socket->getName());
            drawSocketInsight(socket);
        }
    };
    const bool inputs = dynamic_cast<MultiplexLinkPinInput*>(pin)
        || dynamic_cast<MultiplexSignalPinInput*>(pin);

    // Do not require ContextNodeGui here: SOFA contexts use SofaNodeRefGui.
    // The frame graph already contains every relevant pin, so traverse that
    // neutral representation and reuse the normal socket insight renderer.
    auto* contextNode = dynamic_cast<core::BaseNode*>(context);
    FrameNode* root = contextNode ? NodeEditor::findResolvedNode(contextNode) : nullptr;
    std::function<void(FrameNode*)> drawFrameMembers = [&](FrameNode* node) {
        if (!node) return;
        for (FramePin* member : node->pins) {
            if (!member || !member->gui || member->externalGui == pin) continue;
            if (inputs) drawMembers(member->gui->input_sockets());
            else drawMembers(member->gui->output_sockets());
        }
        for (FrameNode* child : node->children) drawFrameMembers(child);
    };
    drawFrameMembers(root);
}

void FramePin::drawExternalMenu(BaseExternalNodePin* pin) {
    // Multiplex membership is edited from the transient renderer, while the
    // operation itself mutates the persistent model through the proxy API.
    if (!pin || !ImGui::BeginPopup("Pin Menu")) return;

    std::string name = pin->getName();
    if (ImGui::InputText("##rename", &name)) {
        if (auto* proxy = dynamic_cast<ProxyInputPin*>(pin)) proxy->get_proxy()->setName(name);
        else if (auto* proxy = dynamic_cast<ProxyOutputPin*>(pin)) proxy->get_proxy()->setName(name);
        else if (auto* mux = dynamic_cast<MultiplexLinkPinInput*>(pin)) mux->getMultiplex()->setName(name);
        else if (auto* mux = dynamic_cast<MultiplexLinkPinOutput*>(pin)) mux->getMultiplex()->setName(name);
        else if (auto* mux = dynamic_cast<MultiplexSignalPinInput*>(pin)) mux->getMultiplex()->setName(name);
        else if (auto* mux = dynamic_cast<MultiplexSignalPinOutput*>(pin)) mux->getMultiplex()->setName(name);
    }

    const bool multiplex = pin->iconKind() != BaseExternalNodePin::IconKind::Proxy;
    if (multiplex && ImGui::MenuItem("Delete")) pin->querry_deletePin();
    if (multiplex && ImGui::BeginMenu("Multiplex")) {
        ContextNodeGui* group = nullptr;
        if (auto* mux = dynamic_cast<MultiplexLinkPinInput*>(pin))
            group = NodeEditor::toGui<ContextNodeGui>(mux->getMultiplex()->getNodeContext());
        else if (auto* mux = dynamic_cast<MultiplexLinkPinOutput*>(pin))
            group = NodeEditor::toGui<ContextNodeGui>(mux->getMultiplex()->getNodeContext());
        else if (auto* mux = dynamic_cast<MultiplexSignalPinInput*>(pin))
            group = NodeEditor::toGui<ContextNodeGui>(mux->getMultiplex()->getNodeContext());
        else if (auto* mux = dynamic_cast<MultiplexSignalPinOutput*>(pin))
            group = NodeEditor::toGui<ContextNodeGui>(mux->getMultiplex()->getNodeContext());

        auto drawCandidates = [pin](auto&& sockets) {
            for (BaseSocket* socket : sockets) {
                if (!pin->internal_canConnect(socket, nullptr)) continue;
                bool selected = false;
                if (auto* mux = dynamic_cast<MultiplexLinkPinInput*>(pin)) selected = mux->isMultiplexed(socket);
                else if (auto* mux = dynamic_cast<MultiplexLinkPinOutput*>(pin)) selected = mux->isMultiplexed(socket);
                else if (auto* mux = dynamic_cast<MultiplexSignalPinInput*>(pin)) selected = mux->isMultiplexed(socket);
                else if (auto* mux = dynamic_cast<MultiplexSignalPinOutput*>(pin)) selected = mux->isMultiplexed(socket);
                std::string label = std::string(socket->getConnectable()->getConnectableOwner()->getName())
                    + "::" + socket->getName();
                if (ImGui::Checkbox(label.c_str(), &selected)) {
                    if (selected) pin->internal_connect(socket);
                    else pin->internal_disconnect(socket);
                }
            }
        };
        if (group) {
            if (dynamic_cast<MultiplexLinkPinInput*>(pin) || dynamic_cast<MultiplexSignalPinInput*>(pin))
                drawCandidates(group->all_input_sockets());
            else
                drawCandidates(group->all_output_sockets());
        }
        ImGui::EndMenu();
    }
    ImGui::EndPopup();
}

double FramePin::drawList(BaseNodeViewer* view, const std::vector<FramePin*>& pins, float width) {
    // Build directional buckets before drawing. Inputs and outputs share rows;
    // in/out values and tasks occupy full-width sections. Returning the widest
    // required row lets FrameNode update its persistent minimum size.
    std::vector<FramePin*> inouts, inputs, outputs, tasks;
    for (FramePin* pin : pins) {
        if (!pin || !pin->gui || !pin->gui->isVisible() || !NodeEditor::accepts(pin->gui)) continue;
        switch (pin->gui->getPinType()) {
        case NodePinGui::PIN_INOUT: inouts.push_back(pin); break;
        case NodePinGui::PIN_INPUT: inputs.push_back(pin); break;
        case NodePinGui::PIN_OUTPUT: outputs.push_back(pin); break;
        case NodePinGui::PIN_TASK: tasks.push_back(pin); break;
        }
    }
    float inWidth = 0, outWidth = 0, inoutWidth = 0, taskWidth = 0;
    if (!inouts.empty()) {
        ImGui::Dummy(ImVec2(0, 0));
        for (FramePin* pin : inouts) inoutWidth = std::max(inoutWidth, pin->draw(view, width));
    }
    if (!inputs.empty() || !outputs.empty()) {
        const float y = ImGui::GetCursorPosY();
        ImGui::Dummy(ImVec2(0, 0));
        for (FramePin* pin : inputs) inWidth = std::max(inWidth, pin->draw(view, width));
        const float inputBottom = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(y); ImGui::Dummy(ImVec2(0, 0));
        for (FramePin* pin : outputs) outWidth = std::max(outWidth, pin->draw(view, width));
        ImGui::SetCursorPosY(std::max(inputBottom, ImGui::GetCursorPosY()));
        ImGui::Dummy(ImVec2(0, 0));
    }
    if (!tasks.empty()) {
        if (!inouts.empty() || !inputs.empty() || !outputs.empty())
            drawSectionSeparator(width - size_padding_x());
        for (FramePin* pin : tasks) taskWidth = std::max(taskWidth, pin->draw(view, width));
    }
    return std::max({inWidth + outWidth + 100.f, inoutWidth, taskWidth});
}

void FramePin::collectLinks(std::unordered_set<LinkGui*>& links) const {
    // The set deduplicates links reachable through both endpoint pins.
    if (gui) gui->get_links(links);
}

double FrameNode::drawPins(BaseNodeViewer* view, bool tasks) const {
    // Context drawing requests data and task sections independently so a
    // separator can be placed exactly between non-empty sections.
    std::vector<FramePin*> selected;
    auto const& source = tasks ? taskPins : directPins;
    for (FramePin* pin : source) {
        if (!pin || !pin->gui) continue;
        bool task = pin->gui->getPinType() == NodePinGui::PIN_TASK;
        if (task == tasks) selected.push_back(pin);
    }
    return FramePin::drawList(view, selected, gui->p_size.getValue()[0]);
}

double FrameNode::drawDataAndExportedPins(BaseNodeViewer* view) const {
    // Collapsed contexts merge local data rows with their exported boundary
    // rows. Always apply one shared predicate to label and socket: drawing an
    // invisible FramePin would leave orphan text because drawSocket hides only
    // the socket itself.
    float width = gui->p_size.getValue()[0], inWidth = 0, outWidth = 0, inoutWidth = 0;
    for (FramePin* pin : inoutPins)
        if (isVisiblePin(pin)) inoutWidth = std::max(inoutWidth, pin->draw(view, width));
    float y = ImGui::GetCursorPosY();
    for (FramePin* pin : inputPins)
        if (isVisiblePin(pin)) inWidth = std::max(inWidth, pin->draw(view, width));
    for (FramePin* pin : contextInputs)
        if (!pin->multiplexMember && isVisiblePin(pin))
            inWidth = std::max(inWidth, pin->drawGrouped(view, 0, true));
    float inputBottom = ImGui::GetCursorPosY();
    ImGui::SetCursorPosY(y);
    for (FramePin* pin : outputPins)
        if (isVisiblePin(pin)) outWidth = std::max(outWidth, pin->draw(view, width));
    for (FramePin* pin : contextOutputs)
        if (!pin->multiplexMember && isVisiblePin(pin))
            outWidth = std::max(outWidth, pin->drawGrouped(view, width, false));
    ImGui::SetCursorPosY(std::max(inputBottom, ImGui::GetCursorPosY()));
    ImGui::Dummy({0, 0});
    return std::max<double>(inoutWidth, inWidth + outWidth + 100.f);
}

void FrameNode::drawChildren(BaseNodeViewer* view, Vec2d offset) const {
    // Standard expanded contexts keep child positions relative to the context.
    // Translate only for this draw, then immediately restore persistent state.
    float z = ed::GetNodeZPosition(gui->getId());
    Vec4f color = resolveColor ? resolveColor(view) : Vec4f(0.3f, 0.3f, 0.3f, 1.f);
    for (FrameNode* child : children) {
        if (!EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), child->domain)) continue;
        ed::SetNodeZPosition(child->gui->getId(), z + 1);
        ed::PushStyleColor(ed::StyleColor_NodeBorder, ImVec4(color[0], color[1], color[2], 255));
        ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 3);
        if (child->translatePersistent) child->translatePersistent(offset);
        child->draw(view);
        if (child->translatePersistent) child->translatePersistent(-offset);
        ed::PopStyleColor(); ed::PopStyleVar();
    }
}

void FrameNode::drawExportedPins(BaseNodeViewer* view) const {
    // Expanded boundary pins are positioned in canvas coordinates alongside
    // the context background, not in the node header's local ImGui flow.
    float x0 = gui->p_position.getValue()[0] + size_padding_x();
    float y0 = gui->p_position.getValue()[1] + gui->m_header_size[1] + 5;
    float width = gui->p_size.getValue()[0];
    Vec2d input{x0, y0}, output{x0 + width - 55, y0};
    for (FramePin* pin : contextInputs) if (!pin->multiplexMember && EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain)) { pin->drawExpanded(view, input[0], input[1]); input[1] += 25; }
    for (FramePin* pin : contextOutputs) if (!pin->multiplexMember && EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain)) { pin->drawExpanded(view, output[0], output[1]); output[1] += 25; }
}

void FrameNode::drawBoundaryIcons(BaseNodeViewer* view, ImVec2 position, bool inputs) const {
    // Boundary icons live in an overlay child window. They are visual hover
    // targets; invisible anchor nodes below provide the actual editor pins.
    auto const& boundary = inputs ? contextInputs : contextOutputs;
    auto* context = dynamic_cast<core::Allocator*>(model);
    for (FramePin* pin : boundary) {
        if (pin->multiplexMember || !pin->externalGui ||
            !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain)) continue;
        ImGui::SetCursorScreenPos(position);
        ImGui::PushID(pin->externalGui);
        ImGui::BeginChild("", {24.f, 24.f}, ImGuiChildFlags_None, ImGuiWindowFlags_NoInputs);
        FramePin::drawExternalIcon(pin->externalGui);
        ImGui::EndChild();
        ImGui::PopID();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            view->draw_tool_tip(context, [pin]() {
                ImGui::Text("%s", pin->externalGui->getName());
                ImGui::SeparatorText("Connected outside this context");
                if (pin->multiplexEndpoint) {
                    FramePin::drawExternalInsight(pin->externalGui);
                    return;
                }
                auto* connectable = pin->externalGui->getExternalSocket()->getConnectable();
                if (connectable)
                    for (auto* outside : connectable->connectedTo()) ImGui::Text("%s", outside->getName());
            });
        }
        position.y += 25.f;
    }
}

void FrameNode::drawBoundaryAnchors(ImVec2 position, bool inputs) const {
    // imgui-node-editor links require pins inside nodes. Transparent one-pixel
    // nodes bridge overlay boundary icons to the canvas link system.
    position += inputs ? ImVec2{21.f, 11.f} : ImVec2{5.f, 11.f};
    auto const& boundary = inputs ? contextInputs : contextOutputs;
    ed::PinKind kind = inputs ? ed::PinKind::Output : ed::PinKind::Input;
    for (FramePin* pin : boundary) {
        if (pin->multiplexMember || !pin->externalGui ||
            !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain)) continue;
        auto nodeId = pin->externalGui->getAnchorNodeId();
        auto pinId = pin->externalGui->getInternalSocket()->getId();
        if (!NodeEditor::registerNodeId(nodeId, "context boundary") ||
            !NodeEditor::registerPinId(pinId, "context boundary")) { position.y += 25.f; continue; }
        ed::PushStyleVar(ed::StyleVar_NodePadding, {0, 0, 0, 0});
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.f);
        ed::BeginNode(nodeId);
        ed::SetNodePosition(nodeId, ed::ScreenToCanvas(position));
        ed::BeginPin(pinId, kind);
        ImGui::Dummy({1, 1});
        ed::EndPin(); ed::EndNode();
        ImGui::PopStyleVar(); ed::PopStyleVar();
        position.y += 25.f;
    }
}

FrameNode& FrameNode::addChild(FrameNodeLayout childLayout, BaseNodeGui* childGui,
                               NodeActionGui* childAction) {
    // Plugin-created children are owned by this transient record. They do not
    // create persistent GUI ownership or survive the current frame graph.
    auto child = std::make_unique<FrameNode>();
    child->layout = childLayout;
    child->layoutPolicy = layoutPolicy;
    child->gui = childGui;
    child->actionGui = childAction ? childAction : childGui;
    child->parent = this;
    child->domain = GraphDomain::Data | GraphDomain::Task;
    if (childGui) child->frameId = childGui->getId();
    FrameNode* result = child.get();
    ownedChildren.push_back(std::move(child));
    children.push_back(result);
    return *result;
}

FramePin* FrameNode::addPin(core::InternalDataOwner* owner, bool direct, bool header) {
    // Reuse the graph-wide record when the model traversal already discovered
    // this pin. Presentation-only pins fall back to ownedPins.
    if (!owner) return nullptr;
    NodePinGui* pinGui = NodeEditor::toPinGui(owner);
    if (!pinGui) return nullptr;
    for (FramePin* existing : pins)
        if (existing && existing->gui == pinGui) return existing;
    auto pin = std::make_unique<FramePin>();
    pin->model = owner;
    pin->gui = pinGui;
    pin->externalGui = dynamic_cast<BaseExternalNodePin*>(pinGui);
    pin->domain = GraphDomain::Data | GraphDomain::Task;
    pinGui->buildFrame(*pin);
    FramePin* result = pin.get();
    ownedPins.push_back(std::move(pin));
    pins.push_back(result);
    if (direct) directPins.push_back(result);
    if (header) {
        headerPins.push_back(result);
        interfacePin = result;
    }
    return result;
}

void FrameNode::finalizePins() {
    // This must run after all task dependencies were added. It classifies the
    // direct draw order and resolves nested task inputs/outputs by owner.
    std::unordered_map<core::InternalDataOwner*, FramePin*> byOwner;
    for (FramePin* pin : pins)
        if (pin && pin->model) byOwner.emplace(pin->model, pin);
    for (FramePin* pin : pins) {
        if (!pin || !pin->task) continue;
        for (auto* input : pin->task->get_inputs())
            if (auto* owner = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                if (auto found = byOwner.find(owner); found != byOwner.end())
                    pin->taskInputs.push_back(found->second);
        for (auto* output : pin->task->getOutputSignals())
            if (auto found = byOwner.find(output); found != byOwner.end())
                pin->taskOutputs.push_back(found->second);
    }
}

void FrameNode::drawLayoutPolicyMenu(ContextNodeGui* context) {
    // The menu changes persistent policy. Explicit recomputation is kept
    // separate from the automatic per-frame policy evaluation in build().
    if (!context || !ImGui::BeginMenu("Layout policy")) return;
    const FrameLayoutPolicy current = context->getLayoutPolicy();
    if (ImGui::MenuItem("Saved positions", nullptr, current == FrameLayoutPolicy::Stored))
        context->setLayoutPolicy(FrameLayoutPolicy::Stored);
    if (ImGui::MenuItem("Initialize missing", nullptr,
                        current == FrameLayoutPolicy::InitializeMissing)) {
        context->setLayoutPolicy(FrameLayoutPolicy::InitializeMissing);
        UpdateLayout::initialize_missing_layout(context->getNodeContext());
    }
    if (ImGui::MenuItem("Continuous", nullptr, current == FrameLayoutPolicy::Continuous))
        context->setLayoutPolicy(FrameLayoutPolicy::Continuous);
    ImGui::Separator();
    if (ImGui::MenuItem("Recompute now"))
        UpdateLayout::update_layout(context->getNodeContext());
    ImGui::EndMenu();
}

double FrameNode::drawExternalSockets(BaseNodeViewer* view, double width) const {
    // A collapsed tree branch still exposes sockets connected outside that
    // branch. Forced visibility is already frozen for the current frame.
    double inputWidth = 0, outputWidth = 0;
    const float x = ImGui::GetCursorPosX(), y = ImGui::GetCursorPosY();
    for (BaseSocket* socket : externalInputs) {
        if (!socket || !socket->isForcedVisible()) continue;
        const double textWidth = ImGui::CalcTextSize(socket->getName()).x;
        FramePin::drawSocket(view, socket);
        ImGui::SameLine();
        ImGui::TextUnformatted(socket->getName());
        inputWidth = std::max(inputWidth, textWidth + PIN_ICON_SIZE);
    }
    ImGui::SetCursorPosY(y);
    for (BaseSocket* socket : externalOutputs) {
        if (!socket || !socket->isForcedVisible()) continue;
        const ImVec2 text = ImGui::CalcTextSize(socket->getName());
        const float pinY = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(pinY + (PIN_ICON_SIZE - text.y) * 0.5f);
        // `width` is already the usable tree-item width. Subtracting node
        // padding again shifts these sockets left of the interface column.
        ImGui::SetCursorPosX(x + width - text.x - PIN_ICON_SIZE);
        ImGui::TextUnformatted(socket->getName());
        ImGui::SetCursorPosX(x + width - PIN_ICON_SIZE);
        ImGui::SetCursorPosY(pinY);
        FramePin::drawSocket(view, socket);
        outputWidth = std::max(outputWidth, static_cast<double>(text.x + PIN_ICON_SIZE));
    }
    ImGui::Dummy({0, 0});
    return inputWidth + outputWidth;
}

double FrameNode::measureTreeContentWidth(double indent) const {
    // Preflight pass for SOFA trees. It estimates intrinsic row widths without
    // submitting nodes, then includes hierarchy indentation in one shared
    // column width. This prevents size feedback from Node Editor padding.
    double measured = std::max(ImGui::CalcTextSize(title.c_str()).x,
        ImGui::CalcTextSize(subtitle.c_str()).x);
    if (expandable) measured += PIN_ICON_SIZE;
    if (interfacePin) measured += PIN_ICON_SIZE;

    double inputWidth = 0, outputWidth = 0, otherWidth = 0;
    for (const FramePin* pin : directPins) {
        if (!isVisiblePin(pin)) continue;
        const double labelWidth = ImGui::CalcTextSize(pin->label.c_str()).x + PIN_ICON_SIZE;
        switch (pin->gui->getPinType()) {
        case NodePinGui::PIN_INPUT: inputWidth = std::max(inputWidth, labelWidth); break;
        case NodePinGui::PIN_OUTPUT: outputWidth = std::max(outputWidth, labelWidth); break;
        case NodePinGui::PIN_INOUT: otherWidth = std::max(otherWidth, labelWidth + PIN_ICON_SIZE); break;
        case NodePinGui::PIN_TASK: otherWidth = std::max(otherWidth, labelWidth); break;
        }
    }
    measured = std::max({measured, inputWidth + outputWidth + 100.0, otherWidth});

    double externalInput = 0, externalOutput = 0;
    for (BaseSocket* socket : externalInputs)
        if (socket && socket->isForcedVisible())
            externalInput = std::max(externalInput,
                static_cast<double>(ImGui::CalcTextSize(socket->getName()).x + PIN_ICON_SIZE));
    for (BaseSocket* socket : externalOutputs)
        if (socket && socket->isForcedVisible())
            externalOutput = std::max(externalOutput,
                static_cast<double>(ImGui::CalcTextSize(socket->getName()).x + PIN_ICON_SIZE));
    measured = std::max(measured, externalInput + externalOutput);

    measured += indent;
    for (const FrameNode* child : children)
        if (child && !child->detached)
            measured = std::max(measured, child->measureTreeContentWidth(indent + 15.0));
    return stablePixel(std::max(80.0, measured));
}

Vec2d FrameNode::drawTreeItem(BaseNodeViewer* view, double x, double y,
                              double width, double indent, bool standalone) const {
    // Tree drawing is deterministic: the parent supplies a shared column,
    // children consume indentation from that column, and rows are stacked
    // vertically from measured Node Editor heights.
    if (layout == FrameNodeLayout::TreeBranch && detached && !standalone) {
        // A detached branch is represented twice conceptually but never with
        // the same ID: a placeholder remains in the tree and the real node is
        // drawn later at its saved standalone position.
        if (!NodeEditor::registerNodeId(placeholderId, "FrameNode::treePlaceholder")) return {};
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(0.6, 0.1, 0.0, 0.9));
        ed::BeginNode(placeholderId);
        ed::SetNodePosition(placeholderId, ImVec2(x, y));
        ImGui::Dummy(ImVec2(width - indent, 0));
        drawHeaderText(width - indent, title.c_str(), "[DETACHED]");
        ed::EndNode();
        ed::PopStyleColor();
        return {width - indent, ed::GetNodeSize(placeholderId).y};
    }

    const ed::NodeId id = frameId ? frameId : (gui ? gui->getId() : ed::NodeId::Invalid);
    if (!id || !NodeEditor::registerNodeId(id, "FrameNode::treeItem")) return {};
    const bool leaf = layout == FrameNodeLayout::TreeLeaf;
    const Vec4f color = leaf ? view->get_task_color() : Vec4f(1.0, 0.3, 0.0, 0.9);
    // `width` is the common tree column. Indentation consumes space on the
    // left, so every attached item keeps the same right edge.
    const double contentWidth = std::max(1.0, width - indent);
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(color[0], color[1], color[2], color[3]));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, color[3]);
    ed::BeginNode(id);
    ed::SetNodePosition(id, ImVec2(x + indent, y));
    const ImVec2 origin = ImGui::GetCursorPos();
    if (interfacePin) {
        ImGui::SetCursorPosX(origin.x + contentWidth - PIN_ICON_SIZE);
        interfacePin->draw(view, contentWidth);
        ImGui::SetCursorPos(origin);
    }
    double resultWidth = std::max(contentWidth,
        static_cast<double>(drawHeaderText(contentWidth - (leaf ? 10 : 0), title.c_str(),
                                           subtitle.empty() ? nullptr : subtitle.c_str(), this)));
    const bool collapsed = !leaf && expandable && !expanded;
    const bool hasExternal = collapsed && (std::any_of(externalInputs.begin(), externalInputs.end(),
        [](BaseSocket* socket) { return socket && socket->isForcedVisible(); })
        || std::any_of(externalOutputs.begin(), externalOutputs.end(),
        [](BaseSocket* socket) { return socket && socket->isForcedVisible(); }));
    if (hasVisiblePins(directPins) || hasExternal) drawSectionSeparator(contentWidth);
    resultWidth = std::max(resultWidth, FramePin::drawList(view, directPins,
                                                           contentWidth + size_padding_x()));
    if (!leaf && gui) {
        if (expandable && !expanded)
            resultWidth = std::max(resultWidth, drawExternalSockets(view, contentWidth));
    }
    // Width must be constrained from the node-local origin. Pin rendering may
    // leave the cursor shifted to the right; using that cursor would add the
    // shift (and visually the tree indentation) to the node width.
    ImGui::SetCursorPosX(origin.x);
    ImGui::Dummy(ImVec2(contentWidth, 0));
    ed::EndNode();
    ImGui::PopStyleVar();
    ed::PopStyleColor();

    const ImVec2 actual = ed::GetNodePosition(id);
    const ImVec2 actualSize = ed::GetNodeSize(id);
    const float nodeHeight = actualSize.y;
    // Node Editor may enlarge a node beyond our requested content width (long
    // labels, interface pins, padding). Propagate its measured right edge to
    // the root frame instead of relying on the pre-draw width estimate.
    resultWidth = std::max(resultWidth,
        static_cast<double>(actual.x - x + actualSize.x));
    double bottom = y;
    if (!leaf && expandable && expanded) {
        for (FrameNode* child : children) {
            Vec2d childSize = child->drawTreeItem(view, x, bottom + nodeHeight, width, indent + 15);
            resultWidth = std::max(resultWidth, childSize[0]);
            bottom += childSize[1] + 2;
        }
        ImGui::GetWindowDrawList()->AddLine(
            ImVec2(actual.x + 5, actual.y + nodeHeight),
            ImVec2(actual.x + 5, actual.y + nodeHeight + bottom - y - 5),
            ImColor(200, 200, 200, 255), 5.0f);
    }
    const double height = nodeHeight + bottom - y;
    if (gui) {
        // Keep the persistent layout size independent from Node Editor's
        // measured padding. Feeding actualSize back here grows the node again
        // on every frame.
        gui->p_size.setValue({stablePixel(contentWidth), stablePixel(height)});
        gui->m_absolute_position = {actual.x, actual.y};
    }
    return {resultWidth, height};
}

void FrameNode::drawDetachedItems(BaseNodeViewer* view) const {
    // Second tree pass: placeholders have already reserved hierarchy space;
    // now draw each real detached branch at its persistent canvas position.
    if (layout == FrameNodeLayout::TreeBranch && detached && gui) {
        const Vec2d position = gui->p_position.getValue();
        drawTreeItem(view, position[0], position[1], gui->p_size.getValue()[0], 0, true);
    }
    for (FrameNode* child : children) child->drawDetachedItems(view);
}

void FrameNode::drawTreeRoot(BaseNodeViewer* view) const {
    // The root orchestrates the SOFA column. Width is calculated before any
    // node submission; the decoration rectangle is calculated afterwards from
    // actual right/bottom extents and never fed back into the layout width.
    if (!gui || !NodeEditor::registerNodeId(gui->getId(), "FrameNode::treeRoot")) return;
    const Vec2d position = gui->p_position.getValue();
    const double contentWidth = measureTreeContentWidth();
    const double width = contentWidth + size_padding_x();
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(1.0, 0.3, 0.0, 0.9));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.9f);
    ed::BeginNode(gui->getId());
    ed::SetNodePosition(gui->getId(), {static_cast<float>(position[0]), static_cast<float>(position[1])});
    const ImVec2 origin = ImGui::GetCursorPos();
    gui->m_header_size[0] = drawHeaderText(width, title.c_str(),
        subtitle.empty() ? nullptr : subtitle.c_str(), this);
    const bool hasExternal = expandable && !expanded
        && (std::any_of(externalInputs.begin(), externalInputs.end(),
            [](BaseSocket* socket) { return socket && socket->isForcedVisible(); })
            || std::any_of(externalOutputs.begin(), externalOutputs.end(),
            [](BaseSocket* socket) { return socket && socket->isForcedVisible(); }));
    if (hasVisiblePins(directPins) || hasExternal)
        drawSectionSeparator(width - size_padding_x());
    double requiredWidth = FramePin::drawList(view, directPins, width);
    if (expandable && !expanded)
        requiredWidth = std::max(requiredWidth, drawExternalSockets(view, width));
    gui->m_header_size[0] = std::max(gui->m_header_size[0], requiredWidth);
    gui->m_header_size[1] = ImGui::GetCursorPosY() - origin.y;
    ImGui::SetCursorPosX(origin.x);
    ImGui::Dummy(ImVec2(width - size_padding_x(), 0));
    ed::EndNode();
    ImGui::PopStyleVar();
    ed::PopStyleColor();

    const ImVec2 rootSize = ed::GetNodeSize(gui->getId());
    double rectangleWidth = std::max<double>(contentWidth, rootSize.x);
    double bottom = position[1] + rootSize.y + 5;
    if (expandable && expanded) {
        for (FrameNode* child : children) {
            Vec2d size = child->drawTreeItem(view, position[0], bottom, contentWidth, 0);
            rectangleWidth = std::max(rectangleWidth, size[0]);
            bottom += size[1] + 2;
        }
        const ImVec2 actual = ed::GetNodePosition(gui->getId());
        const float treeHeight = bottom - position[1];
        ImGui::GetWindowDrawList()->AddRect(
            ImVec2(actual.x, actual.y + ed::GetNodeSize(gui->getId()).y),
            ImVec2(actual.x + rectangleWidth + 2, actual.y + treeHeight + 2),
            ImColor(200, 200, 200, 200), ed::GetStyle().NodeRounding,
            ImDrawFlags_RoundCornersAll, 3.0f);
        gui->p_size.setValue({stablePixel(width),
                              stablePixel(bottom - position[1] + size_padding_y())});
    } else {
        gui->p_size.setValue({stablePixel(std::max(width, gui->m_header_size[0] + size_padding_x())),
                              stablePixel(gui->m_header_size[1] + size_padding_y())});
    }
    drawDetachedItems(view);
    const ImVec2 absolute = ed::GetNodePosition(gui->getId());
    gui->m_absolute_position = {absolute.x, absolute.y};
}

void FrameNode::draw(BaseNodeViewer* view) const {
    // Single canvas rendering entry point. Layout selects behavior as data;
    // there are intentionally no specialized FrameNode renderer subclasses.
    if (!gui) return;
    taskTooltipClaimed = false;
    if (layout == FrameNodeLayout::TreeRoot) {
        drawTreeRoot(view);
        return;
    }

    // Context rendering is migrated separately because it owns nested canvas
    // geometry. Ordinary nodes are rendered entirely from this resolved record.
    if (contextCanvas) {
        // Contexts own a child canvas area. Collapsed mode renders exported
        // pins as header rows; expanded mode draws children and boundary
        // overlays after the context node itself has been submitted.
        auto* state = gui;
        if (!NodeEditor::registerNodeId(state->getId(), "FrameNode::drawContext")) return;
        if (beginDraw) beginDraw();
        Vec4f color = resolveColor ? resolveColor(view) : Vec4f(0.3f, 0.3f, 0.3f, 1.f);
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(color[0], color[1], color[2], color[3]));
        Vec2d const& position = state->p_position.getValue();
        Vec2d& size = state->p_size.beginEdit();
        ed::BeginNode(state->getId());
        ed::SetNodePosition(state->getId(), ImVec2(position[0], position[1]));
        ImVec2 origin = ImGui::GetCursorPos();
        state->m_header_size[0] = drawFrameHeader(*this, view, size[0]);

        const bool hasData = hasVisiblePins(inoutPins) || hasVisiblePins(inputPins)
            || hasVisiblePins(outputPins) || hasVisiblePins(contextInputs)
            || hasVisiblePins(contextOutputs);
        const bool hasTasks = hasVisiblePins(taskPins);
        if (hasData || hasTasks) drawSectionSeparator(size[0] - size_padding_x());
        double pinsWidth = 0;
        if (!expanded) {
            if (hasData) pinsWidth = drawDataAndExportedPins(view);
            if (hasData && hasTasks) drawSectionSeparator(size[0] - size_padding_x());
            if (hasTasks) pinsWidth = std::max(pinsWidth, drawPins(view, true));
            state->m_header_size[1] = ImGui::GetCursorPosY() - origin.y + size_padding_y();
            size[0] = stablePixel(std::max(state->m_header_size[0], pinsWidth));
            size[1] = stablePixel(state->m_header_size[1]);
        } else {
            if (hasData) pinsWidth = drawPins(view, false);
            if (hasData && hasTasks) drawSectionSeparator(size[0] - size_padding_x());
            if (hasTasks) pinsWidth = std::max(pinsWidth, drawPins(view, true));
            state->m_header_size[1] = ImGui::GetCursorPosY() - origin.y + size_padding_y();
            if (!ImGui::IsKeyDown(ImGuiKey_LeftCtrl) && fitChildren) fitChildren(view);
            ImGui::Dummy(ImVec2(size[0] - size_padding_x(), 0));
        }
        ImVec2 p0(position[0], position[1]);
        ImVec2 extent(size[0], size[1]);
        ImGui::GetWindowDrawList()->AddRectFilled(
            p0, p0 + extent, ImColor(color[0], color[1], color[2], 0.2),
            ImGui::GetTextLineHeight(), ImDrawFlags_RoundCornersAll);
        ed::EndNode();
        ed::PopStyleColor();

        if (ed::GetHoveredNode() == state->getId() && !ed::GetHoveredPin()
            && !taskTooltipClaimed) {
            auto* tooltipModel = model;
            view->draw_tool_tip(tooltipModel, [this, tooltipModel]() {
                ImGui::Text("Class: %s", core::helper::NameDecoder::decodeClassName(typeid(*tooltipModel)).c_str());
                ImGui::Text("Template: %s", core::helper::NameDecoder::decodeTemplateName(typeid(*tooltipModel)).c_str());
                ImGui::Text("Namespace: %s", core::helper::NameDecoder::decodeNamespaceName(typeid(*tooltipModel)).c_str());
                ImGui::Separator();
                ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                ImGui::TextWrapped("%s", tooltipModel->getDescription());
                ImGui::PopStyleColor();
                if (!tooltipLines.empty()) ImGui::SeparatorText("Tasks");
                for (const std::string& line : tooltipLines)
                    ImGui::TextWrapped("%s", line.c_str());
                for (core::SignalContainer* signals : tooltipSignals)
                    FramePin::drawSignalInsight(signals);
            });
        }
        if (expanded) {
            drawExportedPins(view);
            drawChildren(view, state->p_position.getValue() + Vec2d(0, state->m_header_size[1]));
            if (drawContextResize) drawContextResize(view, p0, extent);
        }
        state->p_size.endEdit();
        ImVec2 absolute = ed::GetNodePosition(state->getId());
        state->m_absolute_position = Vec2d(absolute.x, absolute.y);
        return;
    }

    // Ordinary nodes share one header/data/task/widget section layout.
    auto* state = gui;
    if (!NodeEditor::registerNodeId(state->m_ID, "FrameNode::draw"))
        return;

    Vec2d const& position = state->p_position.getValue();
    Vec2d& size = state->p_size.beginEdit();
    if (ed::GetHoveredNode() == state->getId() && !ed::GetHoveredPin()) {
        auto* tooltipModel = model;
        view->draw_tool_tip(tooltipModel, [tooltipModel]() {
            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 15.0f);
            ImGui::Text("Class: %s", core::helper::NameDecoder::decodeClassName(typeid(*tooltipModel)).c_str());
            ImGui::Text("Template: %s", core::helper::NameDecoder::decodeTemplateName(typeid(*tooltipModel)).c_str());
            ImGui::Text("Namespace: %s", core::helper::NameDecoder::decodeNamespaceName(typeid(*tooltipModel)).c_str());
            ImGui::Separator();
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(180, 180, 180, 255));
            ImGui::Text("%s", tooltipModel->getDescription());
            ImGui::PopStyleColor();
            ImGui::PopTextWrapPos();
        });
    }

    Vec4f color = resolveColor ? resolveColor(view) : Vec4f(0.3f, 0.3f, 0.3f, 1.f);
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(color[0], color[1], color[2], color[3]));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, color[3]);
    ed::BeginNode(state->m_ID);
    ed::SetNodePosition(state->getId(), ImVec2(position[0], position[1]));
    ImVec2 origin = ImGui::GetCursorPos();
    ImGui::Dummy(ImVec2(size[0] - size_padding_x(), size[1] - size_padding_y()));
    ImGui::SetCursorPos(origin);

    state->m_header_size[0] = drawFrameHeader(*this, view, size[0] - size_padding_x()) + size_padding_x();
    state->m_header_size[1] = ImGui::GetCursorPosY() - origin.y + size_padding_y();
    std::vector<FramePin*> dataPins;
    dataPins.reserve(inoutPins.size() + inputPins.size() + outputPins.size());
    for (FramePin* pin : inoutPins) dataPins.push_back(pin);
    for (FramePin* pin : inputPins) dataPins.push_back(pin);
    for (FramePin* pin : outputPins) dataPins.push_back(pin);
    const bool hasData = hasVisiblePins(dataPins);
    const bool hasTasks = hasVisiblePins(taskPins);
    const bool hasWidgetSection = widget && size[1] - state->m_header_size[1] > 20;
    if (hasData || hasTasks || hasWidgetSection)
        drawSectionSeparator(size[0] - size_padding_x());

    ImVec2 pinOrigin = ImGui::GetCursorPos();
    double pinWidth = hasData ? FramePin::drawList(view, dataPins, size[0]) : 0;
    if (hasData && hasTasks) drawSectionSeparator(size[0] - size_padding_x());
    if (hasTasks) pinWidth = std::max(pinWidth, FramePin::drawList(view, taskPins, size[0]));
    if (hasWidgetSection && (hasData || hasTasks))
        drawSectionSeparator(size[0] - size_padding_x());
    state->m_header_size[0] = std::max(state->m_header_size[0], pinWidth);
    state->m_header_size[1] += ImGui::GetCursorPosY() - pinOrigin.y;

    size[0] = stablePixel(std::max(size[0], state->m_header_size[0]));
    size[1] = stablePixel(std::max(size[1], state->m_header_size[1]));
    ed::EndNode();
    ImGui::PopStyleVar();
    ed::PopStyleColor();
    if (drawResize) drawResize(view);
    state->p_size.endEdit();
    ImVec2 absolute = ed::GetNodePosition(state->getId());
    state->m_absolute_position = Vec2d(absolute.x, absolute.y);
}

void FrameNode::renderWidget(int tabsY, BaseNodeViewer* view) const {
    // Widgets are regular ImGui child windows overlaid on the node canvas.
    // Cull them in canvas coordinates and compensate for zoom when mapping to
    // the host window's local cursor coordinates.
    if (!gui) return;
    if (expandable && !expanded) return;
    if (!children.empty()) {
        for (FrameNode* child : children)
            if (EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), child->domain))
                child->renderWidget(tabsY, view);
        return;
    }
    ImVec2 pos = ed::GetNodePosition(gui->getId());
    ImVec2 size = ed::GetNodeSize(gui->getId());
    Vec2d widgetPos(pos.x + 6, pos.y + gui->m_header_size[1] + 6);
    Vec2d widgetSize(size.x - 12, size.y - gui->m_header_size[1] - 12);
    if (widgetSize[1] <= 20) return;
    auto rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
    if (!rect.Overlaps(ImRect(widgetPos[0], widgetPos[1], widgetPos[0] + widgetSize[0], widgetPos[1] + widgetSize[1]))) return;
    auto* widget = this->widget;
    if (!widget) return;
    ImGui::SetCursorPos(ImVec2((widgetPos[0] - rect.Min.x) / ed::GetCurrentZoom(),
                              (widgetPos[1] - rect.Min.y) / ed::GetCurrentZoom() + tabsY));
    ImGui::BeginChild(ImGuiID(reinterpret_cast<std::uintptr_t>(widget)),
                      ImVec2(widgetSize[0] / ed::GetCurrentZoom(), widgetSize[1] / ed::GetCurrentZoom()));
    widget->draw();
    ImGui::EndChild();
}

void FrameNode::collectLinks(std::unordered_set<LinkGui*>& links) const {
    // Traverse the resolved presentation hierarchy, not factories/model APIs.
    for (FramePin* pin : pins)
        pin->collectLinks(links);
    for (FrameNode* child : children)
        child->collectLinks(links);
}

void EditorFrameGraph::clear() {
    // Destroy the previous frame scene and every lookup derived from it. Clear
    // pointer indexes before storage so no stale address can be queried while
    // the new scene is being assembled.
    m_links.clear();
    m_linkIndex.clear();
    m_pinIndex.clear();
    m_pinRecordIndex.clear();
    m_pinGuiIndex.clear();
    m_guiIndex.clear();
    m_nodeIndex.clear();
    m_nodeGuiIndex.clear();
    m_roots.clear();
    m_contextNode = nullptr;
    m_mixedNodes.clear();
    m_dataNodes.clear();
    m_taskNodes.clear();
    m_mixedLinks.clear();
    m_dataLinks.clear();
    m_taskLinks.clear();
    m_linkStorage.clear();
    m_pinStorage.clear();
    m_nodeStorage.clear();
}

void EditorFrameGraph::build(core::ContainerContext* context) {
    // Start a new visibility epoch before resolving anything. Connections
    // discovered later can then force a socket visible for this complete frame
    // without leaking that transient decision into the next one.
    clear();
    BaseSocket::beginVisibilityFrame();
    if (!context)
        return;

    // Pointer stability is required because FrameNode stores child pointers.
    // Reserve the complete subtree before inserting any record.
    std::size_t nodeCount = 0;
    std::size_t pinCount = 0;
    std::function<void(core::BaseNode*, bool)> countNode = [&](core::BaseNode* node, bool forceChildren) {
        ++nodeCount;
        pinCount += iterableSize(node->getParams());
        if (dynamic_cast<core::BaseDataNode*>(node))
            ++pinCount;
        if (auto* links = dynamic_cast<core::BaseLinkContainer*>(node))
            pinCount += iterableSize(links->getLinks()) + iterableSize(links->getDataIn()) + iterableSize(links->getDataOut());
        if (auto* tasks = dynamic_cast<core::TaskContainer*>(node)) {
            for (auto* task : tasks->getTasks()) {
                ++pinCount;
                for (auto* input : task->get_inputs())
                    if (dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                        ++pinCount;
                pinCount += iterableSize(task->getOutputSignals());
            }
        }
        if (auto* child = dynamic_cast<core::BaseNodeContext*>(node)) {
            pinCount += iterableSize(child->inputProxies()) + iterableSize(child->inputMultiplex());
            pinCount += iterableSize(child->outputProxies()) + iterableSize(child->outputMultiplex());
            BaseNodeGui* gui = NodeEditor::toGui(node);
            if (forceChildren || (gui && gui->frameChildrenVisible()))
                for (auto* nested : child->getNodes())
                    countNode(nested, false);
        }
    };
    if (auto* contextNode = dynamic_cast<core::BaseNode*>(context))
        countNode(contextNode, true);
    else
        for (auto* node : context->getNodes()) countNode(node, false);

    // First materialization pass: build the node/pin records and all lookup
    // indexes. The currently opened context is retained as m_contextNode but
    // its children become the visible canvas roots.
    if (auto* contextNode = dynamic_cast<core::BaseNode*>(context)) {
        if (auto* contextRecord = addNode(contextNode, nullptr, true)) {
            m_contextNode = contextRecord;
            m_roots = contextRecord->children;
        }
    } else {
        for (auto* node : context->getNodes()) {
            if (auto* frameNode = addNode(node, nullptr))
                m_roots.push_back(frameNode);
        }
    }
    // Give persistent pin GUIs a chance to select layout, label and endpoints
    // only after all base FramePin records exist.
    for (FramePin& pin : m_pinStorage)
        if (pin.gui) pin.gui->buildFrame(pin);

    // Task rows contain child pins. Resolve these pointers through the indexes
    // instead of querying factories during FramePin::draw.
    for (FramePin& pin : m_pinStorage) {
        if (!pin.task) continue;
        for (auto* input : pin.task->get_inputs())
            if (auto* owner = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                if (auto found = m_pinRecordIndex.find(owner); found != m_pinRecordIndex.end())
                    pin.taskInputs.push_back(found->second);
        for (auto* output : pin.task->getOutputSignals())
            if (auto found = m_pinRecordIndex.find(output); found != m_pinRecordIndex.end())
                pin.taskOutputs.push_back(found->second);
    }
    // Node-specific configuration runs after pin configuration. SOFA and other
    // plugins may add presentation-only children/pins here. `configured`
    // prevents a model record reused by a plugin hierarchy from being applied
    // twice.
    for (FrameNode& node : m_nodeStorage) {
        if (node.gui && !node.configured) node.gui->buildFrame(node);
        node.configured = true;
    }
    // Links are deliberately last: every endpoint now has a FramePin record.
    // notify_connection_to_sockets() establishes forced visibility before the
    // first node is rendered, eliminating traversal-order flicker.
    collectLinks();
    for (LinkGui* link : m_links)
        if (link) link->notify_connection_to_sockets();
    // Layout is also a scene-build concern. Rendering only consumes the final
    // positions and must not initiate model traversal or placement work.
    if (!m_contextNode)
        UpdateLayout::initialize_missing_layout(context);
    for (FrameNode& node : m_nodeStorage) {
        auto* childContext = dynamic_cast<core::BaseNodeContext*>(node.model);
        if (!childContext || node.layout != FrameNodeLayout::Standard) continue;
        if (node.layoutPolicy == FrameLayoutPolicy::InitializeMissing)
            UpdateLayout::initialize_missing_layout(childContext);
        else if (node.layoutPolicy == FrameLayoutPolicy::Continuous)
            UpdateLayout::update_layout(childContext);
    }
    // Cache filtered views once so mixed and split canvases read the same
    // resolved scene without reclassifying nodes during draw.
    rebuildProjections();
}

FrameNode* EditorFrameGraph::addNode(core::BaseNode* node, FrameNode* parent, bool forceChildren) {
    // One persistent GUI corresponds to exactly one FrameNode record. Reusing
    // it is essential for stable IDs and prevents duplicate node submission.
    if (!node)
        return nullptr;

    BaseNodeGui* gui = NodeEditor::toGui(node);
    if (!gui)
        return nullptr;
    if (auto found = m_nodeGuiIndex.find(gui); found != m_nodeGuiIndex.end())
        return found->second;

    m_nodeStorage.push_back({});
    FrameNode& frameNode = m_nodeStorage.back();
    frameNode.model = node;
    frameNode.gui = gui;
    frameNode.parent = parent;
    frameNode.domain = classifyNode(node);
    frameNode.widget = visual::get_widget(node);
    // Generic defaults are resolved during scene construction. Specialized
    // NodeGui::buildFrame implementations may override them declaratively.
    frameNode.title = node->getName();
    frameNode.subtitle = node->getClassName();
    m_guiIndex.emplace(node, gui);
    m_nodeIndex.emplace(node, &frameNode);
    m_nodeGuiIndex.emplace(gui, &frameNode);

    // Collect every render-relevant model endpoint while factory access is
    // allowed, then derive ordered lists used by the generic renderer.
    addPins(frameNode);
    prepareDrawLists(frameNode);

    if (frameNode.domain == GraphDomain::None)
        frameNode.domain = GraphDomain::Data | GraphDomain::Task;

    // Collapsed contexts normally omit their children. forceChildren is used
    // for the context currently opened by NodeView, whose children are roots.
    if (auto* childContext = dynamic_cast<core::BaseNodeContext*>(node)) {
        if (forceChildren || gui->frameChildrenVisible())
            for (auto* child : childContext->getNodes())
                if (auto* childRecord = addNode(child, &frameNode))
                    frameNode.children.push_back(childRecord);
    }
    return &frameNode;
}

void EditorFrameGraph::prepareDrawLists(FrameNode& node) {
    // Preserve collection order within each semantic section. Exported
    // boundary and header pins have separate lists and are not duplicated here.
    for (FramePin* pin : node.directPins) {
        if (!pin || !pin->gui) continue;
        switch (pin->gui->getPinType()) {
        case NodePinGui::PIN_INOUT: node.inoutPins.push_back(pin); break;
        case NodePinGui::PIN_INPUT: node.inputPins.push_back(pin); break;
        case NodePinGui::PIN_OUTPUT: node.outputPins.push_back(pin); break;
        case NodePinGui::PIN_TASK: node.taskPins.push_back(pin); break;
        }
    }
}

FramePin* EditorFrameGraph::addPin(core::InternalDataOwner* owner, FrameNode* node, GraphDomain domain, bool direct) {
    // Owners and GUIs are both indexed because proxies can make different
    // model paths resolve to the same persistent pin GUI.
    if (!owner)
        return nullptr;
    if (auto found = m_pinRecordIndex.find(owner); found != m_pinRecordIndex.end())
        return found->second;

    NodePinGui* gui = NodeEditor::toPinGui(owner);
    if (!gui)
        return nullptr;
    if (auto found = m_pinGuiIndex.find(gui); found != m_pinGuiIndex.end())
        return found->second;

    // Snapshot multiplex classification now. Rendering should not need RTTI or
    // proxy traversal merely to decide whether a row belongs in the boundary.
    bool multiplexMember = false;
    if (auto* proxy = dynamic_cast<core::BaseProxy*>(owner))
        multiplexMember = proxy->isMultiplex();
    auto* externalGui = dynamic_cast<BaseExternalNodePin*>(gui);
    bool multiplexEndpoint = dynamic_cast<core::BaseMultiplexProxy*>(owner) != nullptr;
    m_pinStorage.emplace_back();
    FramePin* result = &m_pinStorage.back();
    result->model = owner;
    result->gui = gui;
    result->externalGui = externalGui;
    result->domain = domain;
    result->multiplexMember = multiplexMember;
    result->multiplexEndpoint = multiplexEndpoint;
    m_pinIndex.emplace(owner, gui);
    m_pinRecordIndex.emplace(owner, result);
    m_pinGuiIndex.emplace(gui, result);
    if (node)
        node->pins.push_back(result);
    if (node && direct)
        node->directPins.push_back(result);
    if (node)
        node->domain |= domain;
    return result;
}

void EditorFrameGraph::addPins(FrameNode& node) {
    // Normalize heterogeneous Assist capabilities into one flat presentation
    // record. A node can simultaneously contribute parameters, links and tasks.
    auto* model = node.model;
    for (auto* parameter : model->getParams())
        addPin(parameter->toConnectable(), &node, GraphDomain::Data);

    // Data nodes are themselves connectables and are rendered as a pin by
    // DataNodeGui in addition to any parameters they own.
    if (auto* data = dynamic_cast<core::BaseDataNode*>(model))
        if (auto* pin = addPin(data, &node, GraphDomain::Data, false)) node.headerPins.push_back(pin);

    if (auto* interface = dynamic_cast<core::BaseInterfaceContainer*>(model)) {
        if (auto* pin = addPin(interface->getDataInterface(), &node, GraphDomain::Data, false)) {
            node.headerPins.push_back(pin);
            node.interfacePin = pin;
        }
    }

    if (auto* links = dynamic_cast<core::BaseLinkContainer*>(model)) {
        for (auto* pin : links->getLinks()) addPin(pin, &node, GraphDomain::Data);
        for (auto* pin : links->getDataIn()) addPin(pin, &node, GraphDomain::Data);
        for (auto* pin : links->getDataOut()) addPin(pin, &node, GraphDomain::Data);
    }
    // Task dependency pins are collected but not direct rows: finalizePins()
    // nests them under their owning task row.
    if (auto* tasks = dynamic_cast<core::TaskContainer*>(model)) {
        for (auto* task : tasks->getTasks()) {
            addPin(task, &node, GraphDomain::Task);
            for (auto* input : task->get_inputs())
                if (auto* connectable = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                    addPin(connectable, &node, GraphDomain::Task, false);
            for (auto* output : task->getOutputSignals())
                addPin(output, &node, GraphDomain::Task, false);
        }
    }

    // Context proxies describe crossings of the context boundary. Keep them
    // separate from ordinary data so collapsed and expanded contexts can use
    // different presentations without rediscovering them.
    if (auto* context = dynamic_cast<core::BaseNodeContext*>(model)) {
        for (auto* pin : context->inputProxies())
            if (auto* record = addPin(pin, &node, classifyPin(pin), false)) node.contextInputs.push_back(record);
        for (auto* pin : context->inputMultiplex())
            if (auto* record = addPin(pin, &node, classifyPin(pin), false)) node.contextInputs.push_back(record);
        for (auto* pin : context->outputProxies())
            if (auto* record = addPin(pin, &node, classifyPin(pin), false)) node.contextOutputs.push_back(record);
        for (auto* pin : context->outputMultiplex())
            if (auto* record = addPin(pin, &node, classifyPin(pin), false)) node.contextOutputs.push_back(record);
    }
}

void EditorFrameGraph::collectLinks() {
    // Link discovery is recursive but deduplicated: both endpoint pins and
    // nested contexts can expose the same persistent LinkGui.
    m_links.clear();
    m_linkStorage.clear();
    m_mixedLinks.clear();
    m_dataLinks.clear();
    m_taskLinks.clear();
    for (FrameNode* node : m_roots)
        node->collectLinks(m_links);

    // The current context itself is not drawn as a node. Collect only its own
    // interface pins; traversing get_links() here would visit every root twice.
    if (m_contextNode) {
        for (FramePin* pin : m_contextNode->directPins) pin->collectLinks(m_links);
        for (FramePin* pin : m_contextNode->contextInputs) pin->collectLinks(m_links);
        for (FramePin* pin : m_contextNode->contextOutputs) pin->collectLinks(m_links);
    }

    // Convert persistent links into resolved frame links. Endpoint FramePins
    // and domain are cached for projection filtering and tooltip/render use.
    for (LinkGui* gui : m_links) {
        FramePin* input = nullptr;
        FramePin* output = nullptr;
        if (gui->getInputSocket()) {
            auto found = m_pinGuiIndex.find(gui->getInputSocket()->get_pin());
            if (found != m_pinGuiIndex.end()) input = found->second;
        }
        if (gui->getOutputSocket()) {
            auto found = m_pinGuiIndex.find(gui->getOutputSocket()->get_pin());
            if (found != m_pinGuiIndex.end()) output = found->second;
        }

        GraphDomain domain = GraphDomain::Data;
        if ((input && hasDomain(input->domain, GraphDomain::Task)) ||
            (output && hasDomain(output->domain, GraphDomain::Task)))
            domain = GraphDomain::Task;

        m_linkStorage.push_back({gui, input, output, domain});
    }

    for (FrameLink& link : m_linkStorage) {
        m_linkIndex.emplace(link.gui, &link);
        m_mixedLinks.push_back(&link);
        if (hasDomain(link.domain, GraphDomain::Data)) m_dataLinks.push_back(&link);
        if (hasDomain(link.domain, GraphDomain::Task)) m_taskLinks.push_back(&link);
    }
}

void EditorFrameGraph::rebuildProjections() {
    // Containers are structural and therefore appear in both split views.
    // Data/task records are otherwise filtered by the domains accumulated from
    // their pins and model capabilities.
    for (FrameNode& node : m_nodeStorage) {
        FrameNode* record = &node;
        m_mixedNodes.push_back(record);
        if (hasDomain(node.domain, GraphDomain::Data) || hasDomain(node.domain, GraphDomain::Container))
            m_dataNodes.push_back(record);
        if (hasDomain(node.domain, GraphDomain::Task) || hasDomain(node.domain, GraphDomain::Container))
            m_taskNodes.push_back(record);
    }
}

const std::vector<FrameNode*>& EditorFrameGraph::nodes(GraphProjection projection) const {
    // Return cached views; never allocate or traverse during canvas drawing.
    switch (projection) {
    case GraphProjection::DataFlow: return m_dataNodes;
    case GraphProjection::TaskFlow: return m_taskNodes;
    case GraphProjection::Mixed: return m_mixedNodes;
    }
    return m_mixedNodes;
}

const std::vector<FrameLink*>& EditorFrameGraph::links(GraphProjection projection) const {
    // Link projections mirror node projections and share the same frame life.
    switch (projection) {
    case GraphProjection::DataFlow: return m_dataLinks;
    case GraphProjection::TaskFlow: return m_taskLinks;
    case GraphProjection::Mixed: return m_mixedLinks;
    }
    return m_mixedLinks;
}

BaseNodeGui* EditorFrameGraph::findGui(core::BaseNode* model) const {
    auto found = m_guiIndex.find(model);
    return found == m_guiIndex.end() ? nullptr : found->second;
}

NodePinGui* EditorFrameGraph::findPin(core::InternalDataOwner* model) const {
    auto found = m_pinIndex.find(model);
    return found == m_pinIndex.end() ? nullptr : found->second;
}

FrameNode* EditorFrameGraph::findNode(core::BaseNode* model) const {
    auto found = m_nodeIndex.find(model);
    return found == m_nodeIndex.end() ? nullptr : found->second;
}

FramePin* EditorFrameGraph::findPin(NodePinGui* gui) const {
    auto found = m_pinGuiIndex.find(gui);
    return found == m_pinGuiIndex.end() ? nullptr : found->second;
}

FrameLink* EditorFrameGraph::findLink(LinkGui* gui) const {
    auto found = m_linkIndex.find(gui);
    return found == m_linkIndex.end() ? nullptr : found->second;
}

bool EditorFrameGraph::accepts(GraphProjection projection, GraphDomain domain) {
    switch (projection) {
    case GraphProjection::Mixed: return true;
    case GraphProjection::DataFlow:
        return hasDomain(domain, GraphDomain::Data) || hasDomain(domain, GraphDomain::Container);
    case GraphProjection::TaskFlow:
        return hasDomain(domain, GraphDomain::Task) || hasDomain(domain, GraphDomain::Container);
    }
    return true;
}

} // namespace assist::visual
