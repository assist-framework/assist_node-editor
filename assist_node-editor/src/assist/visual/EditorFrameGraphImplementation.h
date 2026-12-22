#include <assist/visual/EditorFrameGraph.h>
#include <assist/visual/ContainerDrawPolicy.h>

#include <assist/core/model/Context.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/ProxyLink.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/NodeGeometry.h>
#include <assist/visual/ImGuiCompat.h>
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
#include <cmath>
#include <algorithm>
#include <unordered_map>
#include <cassert>
#include <cctype>

namespace assist::visual {
namespace {

// Task rows are ImGui items but not imgui-node-editor pins. Remember when one
// has claimed the tooltip so a surrounding context does not overwrite it.
thread_local bool taskTooltipClaimed = false;

bool isInternalDataSignalSource(core::InternalDataOwner* owner);
bool taskSignalPinConnected(const FramePin* pin);

bool forceSignalProjectionVisibility(const FramePin* pin) {
    if (!pin || NodeEditor::getActiveProjection() != GraphProjection::TaskFlow
        || !hasDomain(pin->domain, GraphDomain::Task))
        return false;

    if (pin->task)
        return true;

    return taskSignalPinConnected(pin);
}

bool hasVisiblePins(const std::vector<FramePin*>& pins) {
    for (FramePin* pin : pins) {
        if (!pin || !pin->gui ||
            (!pin->presentationOnly && !NodeEditor::accepts(pin->gui))) continue;
        if ((pin->gui->isVisible() || forceSignalProjectionVisibility(pin))
            && EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain))
            return true;
    }
    return false;
}

bool isVisiblePin(const FramePin* pin) {
    return pin && pin->gui
           && (pin->gui->isVisible() || forceSignalProjectionVisibility(pin))
           && (pin->presentationOnly || NodeEditor::accepts(pin->gui))
           && EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain);
}

double sectionSeparatorHeight() {
    // Spacing, Dummy(1 px), Spacing each advance ImGui's cursor by one
    // ItemSpacing.y. Omitting the Dummy's spacing made a pre-sized component
    // background shorter than its content, notably with signal/task sections.
    return 3.0 * ImGui::GetStyle().ItemSpacing.y + 1.0;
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

// ChildCanvas, TreeRoot and TreeBranch are distinct renderers: the drop target
// must share one highlight rule across all of them.
bool pendingGroupingTarget(BaseNodeViewer* view, BaseNodeGui* gui) {
    return view && gui && view->getGroupingGroup() == gui;
}

Vec4f groupDropColor(BaseNodeViewer* view, BaseNodeGui* gui, Vec4f color) {
    if (pendingGroupingTarget(view, gui)) {
        color[0] = std::min(1.0f, color[0] * 1.45f + 0.14f);
        color[1] = std::min(1.0f, color[1] * 1.45f + 0.14f);
        color[2] = std::min(1.0f, color[2] * 1.45f + 0.14f);
    }
    return color;
}

double stablePixel(double value) {
    return std::ceil(std::max(0.0, value));
}

// The custom canvas owns the requested node rectangle explicitly. Keep a tiny
// bottom margin so the last data/task row never visually touches the border.
constexpr double NODE_BOTTOM_BREATHING_ROOM = 8.0;
constexpr float HEADER_VERTICAL_BREATHING_ROOM = 3.0f;
constexpr float HEADER_HORIZONTAL_BREATHING_ROOM = 14.0f;
constexpr float DATA_ROW_EXTRA_Y = 3.0f;

void drawDataRowBackground(float width, float height = 0.0f) {
    width = std::max(1.0f, width);
    if (height <= 0.0f)
        // A data row submits the pin item followed by an extra-height
        // Dummy. Each item advances the cursor by ItemSpacing.y.
        height = std::max<float>(PIN_ICON_SIZE, ImGui::GetTextLineHeight())
                 + 2.0f * ImGui::GetStyle().ItemSpacing.y + DATA_ROW_EXTRA_Y;

    // Keep the historical slightly-blue row separation visible in every theme.
    // Derive it from the selection accent so presets stay coherent, but enforce
    // a real alpha: the previous Header-derived 0.10 alpha was effectively
    // invisible on dark node backgrounds.
    const ImVec4 accent = ed::GetStyle().Colors[ed::StyleColor_SelNodeBorder];
    ImVec4 row(accent.x * 0.22f + 0.08f,
               accent.y * 0.22f + 0.09f,
               accent.z * 0.22f + 0.12f,
               0.30f);
    const ImVec2 min = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddRectFilled(min, min + ImVec2(width, height),
                                              ImGui::ColorConvertFloat4ToU32(row), 3.0f);
}

void safeDummy(ImVec2 size) {
    // Collapsed/group layouts can transiently have a zero/uninitialized extent
    // while their header establishes the minimum size. Never pass negative or
    // non-finite dimensions to Dear ImGui's Dummy().
    if (!std::isfinite(size.x) || !std::isfinite(size.y)) return;
    ImGui::Dummy(ImVec2(std::max(0.0f, size.x), std::max(0.0f, size.y)));
}

bool pinLabelLess(const FramePin* a, const FramePin* b) {
    if (a == b) return false;
    if (!a) return true;
    if (!b) return false;
    auto lower = [](unsigned char c) { return static_cast<char>(std::tolower(c)); };
    const std::string& lhs = a->label;
    const std::string& rhs = b->label;
    const std::size_t n = std::min(lhs.size(), rhs.size());
    for (std::size_t i = 0; i < n; ++i) {
        const char lc = lower(static_cast<unsigned char>(lhs[i]));
        const char rc = lower(static_cast<unsigned char>(rhs[i]));
        if (lc != rc) return lc < rc;
    }
    if (lhs.size() != rhs.size()) return lhs.size() < rhs.size();
    return a < b;
}

void sortPinsByConnections(std::vector<FramePin*>& pins, const EditorFrameGraph* graph = nullptr) {
    if (pins.size() < 2) return; // zero/one pin needs neither sorting nor allocating keys
    // Sort by the *visible departure direction* of each cable rather than by the
    // remote Y alone.  connectionOrderY() projects the source->remote chord onto
    // a fixed horizontal look-ahead.  Consequently a nearby connection strongly
    // attracts its row, while a very distant connection only contributes its
    // local slope.  This is much closer to the tangent/crossing cue perceived by
    // the user and avoids surprising inversions caused by a far-away endpoint.
    struct OrderKey {
        bool positioned = false;
        double y = 0.0;
        bool hasOwn = false;
        double ownY = 0.0;
    };
    auto key = [graph](FramePin* pin) -> OrderKey {
        if (!graph) return {};
        const auto order = graph->connectionOrderY(pin);
        const auto own = graph->renderedPinY(pin);
        return {order.first, order.second, own.first, own.second};
    };

    // Key extraction traverses sockets and can allocate temporary containers.
    // Resolve it exactly once per pin, never from stable_sort's O(n log n)
    // comparison callback. Preserve the same hysteresis/label tie-breakers.
    struct RankedPin {
        FramePin* pin;
        OrderKey order;
    };
    std::vector<RankedPin> ranked;
    ranked.reserve(pins.size());
    for (FramePin* pin : pins)
        ranked.push_back({pin, key(pin)});

    std::stable_sort(ranked.begin(), ranked.end(), [](const RankedPin& a, const RankedPin& b) {
        constexpr double kReorderHysteresis = 3.0; // canvas pixels
        const OrderKey& ka = a.order;
        const OrderKey& kb = b.order;
        if (ka.positioned && kb.positioned && std::abs(ka.y - kb.y) > kReorderHysteresis)
            return ka.y < kb.y;
        if (ka.positioned != kb.positioned) return ka.positioned;
        // Around the hysteresis band, preserve the previous rendered row rather
        // than bouncing between two almost-equivalent cable slopes.
        if (ka.hasOwn && kb.hasOwn && std::abs(ka.ownY - kb.ownY) > 1e-3)
            return ka.ownY < kb.ownY;
        if (ka.hasOwn != kb.hasOwn) return ka.hasOwn;
        return pinLabelLess(a.pin, b.pin);
    });
    for (std::size_t i = 0; i < pins.size(); ++i)
        pins[i] = ranked[i].pin;
}

// Keep the tree visually compact. Vertical resize interaction is resolved by
// NodeView's ASSIST-owned bottom-edge handle, so no extra visible spacing or
// artificial Z ordering is needed to disambiguate adjacent rows.
constexpr double TREE_NODE_GAP = 2.0;

// A detached SOFA branch drawn inside a ChildCanvas needs two positions at
// once: its original relative slot (for the [DETACHED] placeholder) and the
// free absolute canvas position of the real node. Tree layout gets the former
// for free from hierarchy traversal; ChildCanvas does not, because p_position
// is normally the relative child position. Keep that transient presentation
// state here while the node is detached.
struct DetachedCanvasPlacement {
    Vec2d attachedRelativePosition{0.0, 0.0};
    bool freePositionIsAbsolute = false;
    std::weak_ptr<void> guiLifetime;
};

thread_local std::unordered_map<BaseNodeGui*, DetachedCanvasPlacement> detachedCanvasPlacements;

// Widget visibility is presentation state, intentionally kept out of BaseNodeGui
// so changing it does not alter the ABI of external GUI plugins (notably SOFA).
struct WidgetOpenState {
    std::weak_ptr<void> guiLifetime;
    bool open = false;
};
thread_local std::unordered_map<const BaseNodeGui*, WidgetOpenState> widgetOpenStates;

// Never dereference an address from a previous frame to test whether it is
// still alive. Erase dead GUI state by checking only the weak lifetime token.
void pruneDeadPresentationState() {
    for (auto it = detachedCanvasPlacements.begin();
         it != detachedCanvasPlacements.end();) {
        if (it->second.guiLifetime.expired())
            it = detachedCanvasPlacements.erase(it);
        else ++it;
    }
    for (auto it = widgetOpenStates.begin(); it != widgetOpenStates.end();) {
        if (it->second.guiLifetime.expired())
            it = widgetOpenStates.erase(it);
        else ++it;
    }
}

DetachedCanvasPlacement& ensureDetachedCanvasPlacement(FrameNode* child) {
    // Callers only pass rendered children, hence gui is expected to be valid.
    // Keeping the assertion local makes an invalid presentation record fail at
    // the actual source rather than creating a nullptr entry in the cache.
    assert(child && child->gui);
    auto [it, inserted] = detachedCanvasPlacements.try_emplace(child->gui);
    if (inserted || it->second.guiLifetime.expired()) {
        it->second = DetachedCanvasPlacement{};
        it->second.guiLifetime = child->gui->popupLifetime();
        it->second.attachedRelativePosition = child->gui->p_position.getValue();
    }
    return it->second;
}

void restoreAttachedCanvasPlacement(FrameNode* child) {
    if (!child || !child->gui || child->detached) return;
    auto it = detachedCanvasPlacements.find(child->gui);
    if (it == detachedCanvasPlacements.end()) return;
    if (it->second.guiLifetime.expired()) {
        detachedCanvasPlacements.erase(it);
        return;
    }
    child->gui->setPosition(it->second.attachedRelativePosition);
    detachedCanvasPlacements.erase(it);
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

core::InternalDataOwner* signalSourceOwner(core::InternalDataOwner* owner) {
    if (!owner) return nullptr;
    if (auto* proxy = dynamic_cast<core::BaseProxy*>(owner))
        return dynamic_cast<core::InternalDataOwner*>(proxy->getConnectable());
    return owner;
}

core::SignalContainer* signalContainerFor(core::InternalDataOwner* owner) {
    return dynamic_cast<core::SignalContainer*>(signalSourceOwner(owner));
}

bool hasInternalSignals(core::InternalDataOwner* owner) {
    auto* signals = signalContainerFor(owner);
    if (!signals) return false;
    for ([[maybe_unused]] auto* signal : signals->getSignals())
        return true;
    return false;
}

bool isInternalDataSignalSource(core::InternalDataOwner* owner) {
    owner = signalSourceOwner(owner);
    if (!owner) return false;
    if (dynamic_cast<core::BaseLocalTask*>(owner)
        || dynamic_cast<core::TaskInput_BaseConnectable*>(owner)
        || dynamic_cast<core::BaseSignalOut*>(owner))
        return false;
    return hasInternalSignals(owner);
}

bool showAllInternalSignals() {
    auto* view = NodeEditor::getActiveViewer();
    return view && view->get_show_internal_signals();
}

bool signalHasInstalledListener(core::BaseInternalSignal* signal) {
    if (!signal) return false;
    for ([[maybe_unused]] auto* input : signal->getInstalledInputs()) return true;
    for ([[maybe_unused]] auto* requirement : signal->getInstalledRequirements()) return true;
    for ([[maybe_unused]] auto* callback : signal->getInstalledCallbacks()) return true;
    return false;
}

bool signalVisibleInProjection(core::BaseInternalSignal* signal) {
    return signal && (showAllInternalSignals() || signalHasInstalledListener(signal));
}

bool ownerHasVisibleInternalSignal(core::InternalDataOwner* owner) {
    auto* container = signalContainerFor(owner);
    if (!container) return false;
    for (auto* signal : container->getSignals())
        if (signalVisibleInProjection(signal))
            return true;
    return false;
}

bool taskSignalPinConnected(const FramePin* pin) {
    if (!pin || !pin->model) return false;

    if (auto* input = dynamic_cast<core::TaskInput_BaseConnectable*>(pin->model))
        return !input->getConnectectedSignals().empty();

    if (auto* output = dynamic_cast<core::BaseSignalOut*>(pin->model)) {
        for ([[maybe_unused]] auto* connected : output->connectedTo())
            return true;
    }

    return false;
}

double pinItemAdvance() {
    return PIN_ICON_SIZE + ImGui::GetStyle().ItemSpacing.y;
}

double dataRowAdvance() {
    // Ordinary node rows use the explicit DATA_ROW_EXTRA_Y spacer below.
    return PIN_ICON_SIZE + DATA_ROW_EXTRA_Y + 2.0 * ImGui::GetStyle().ItemSpacing.y;
}

double mergedContextDataRowAdvance() {
    // Context rows merge local pins and exported proxies but do not need the
    // extra-height Dummy used by ordinary node lists.
    return PIN_ICON_SIZE + ImGui::GetStyle().ItemSpacing.y;
}

double internalSignalRowAdvance() {
    // drawInternalSignalList() finishes the 24 px signal item with a zero-height
    // Dummy used to commit the cursor, so there are two ImGui item spacings.
    return PIN_ICON_SIZE + 2.0 * ImGui::GetStyle().ItemSpacing.y;
}

std::size_t internalSignalRowCount(const std::vector<FramePin*>& pins) {
    if (NodeEditor::getActiveProjection() != GraphProjection::TaskFlow)
        return 0;

    std::unordered_set<core::SignalContainer*> seen;
    std::size_t count = 0;
    for (const FramePin* pin : pins) {
        if (!pin || !pin->model || !isInternalDataSignalSource(pin->model))
            continue;
        auto* container = signalContainerFor(pin->model);
        if (!container || !seen.insert(container).second)
            continue;
        for (auto* signal : container->getSignals())
            if (signalVisibleInProjection(signal))
                ++count;
    }
    return count;
}

std::size_t visiblePinCount(const std::vector<FramePin*>& pins) {
    return static_cast<std::size_t>(std::count_if(
        pins.begin(), pins.end(), [](const FramePin* pin) { return isVisiblePin(pin); }));
}

// Multiplex members have no individual boundary socket; only their common
// public multiplex endpoint is rendered. Count exactly what the drawer emits.
std::size_t visibleBoundaryPinCount(const std::vector<FramePin*>& pins) {
    return static_cast<std::size_t>(std::count_if(
        pins.begin(), pins.end(), [](const FramePin* pin) {
            return pin && !pin->multiplexMember && isVisiblePin(pin);
        }));
}

double taskRowAdvance(const FramePin* pin) {
    if (!pin || !isVisiblePin(pin))
        return 0.0;

    const double spacing = ImGui::GetStyle().ItemSpacing.y;
    const double textHeight = ImGui::CalcTextSize(pin->label.c_str()).y;
    const double hitHeight = std::max<double>(ImGui::GetFrameHeight(), textHeight + 6.0);

    std::size_t inputs = visiblePinCount(pin->taskInputs);
    const std::size_t outputs = visiblePinCount(pin->taskOutputs);
    if (pin->task && NodeEditor::getActiveProjection() == GraphProjection::TaskFlow) {
        for (auto* input : pin->task->get_inputs())
            if (input && !dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                ++inputs;
        for (auto* requirement : pin->task->get_requirements())
            if (requirement)
                ++inputs;
    }

    // FramePin::draw(Task):
    //   InvisibleButton(name) + spacing
    //   zero Dummy before each input/output branch
    //   max(input, output) child rows
    //   zero Dummy after the merged branch
    // A task child/listener row has no DATA_ROW_EXTRA_Y spacer.
    return hitHeight + 3.0 * spacing
           + static_cast<double>(std::max(inputs, outputs)) * pinItemAdvance();
}

double pinListAdvance(const std::vector<FramePin*>& pins,
                      const std::vector<FramePin*>* signalPins = nullptr,
                      bool compactDataRows = false) {
    std::size_t inouts = 0, inputs = 0, outputs = 0;
    std::vector<const FramePin*> tasks;
    for (const FramePin* pin : pins) {
        if (!pin || !pin->gui || !isVisiblePin(pin))
            continue;
        switch (pin->gui->getPinType()) {
        case NodePinGui::PIN_INOUT: ++inouts; break;
        case NodePinGui::PIN_INPUT: ++inputs; break;
        case NodePinGui::PIN_OUTPUT: ++outputs; break;
        case NodePinGui::PIN_TASK: tasks.push_back(pin); break;
        }
    }

    const double spacing = ImGui::GetStyle().ItemSpacing.y;
    const double rowAdvance = compactDataRows ? mergedContextDataRowAdvance() : dataRowAdvance();
    double height = 0.0;
    if (inouts > 0) {
        // drawList() commits a zero Dummy before the InOut column.
        height += spacing + static_cast<double>(inouts) * rowAdvance;
    }
    if (inputs > 0 || outputs > 0) {
        // One zero Dummy starts each directional branch; one more commits the
        // merged bottom after max(inputBottom, outputBottom).
        height += 2.0 * spacing
                  + static_cast<double>(std::max(inputs, outputs)) * rowAdvance;
    }

    const std::size_t signalRows = internalSignalRowCount(signalPins ? *signalPins : pins);
    height += static_cast<double>(signalRows) * internalSignalRowAdvance();

    if (!tasks.empty()) {
        if (inouts > 0 || inputs > 0 || outputs > 0 || signalRows > 0)
            height += sectionSeparatorHeight();
        for (const FramePin* task : tasks)
            height += taskRowAdvance(task);
    }
    return height;
}

double dataAndExportedPinsAdvance(const FrameNode& node) {
    const std::size_t inouts = visiblePinCount(node.inoutPins);
    const std::size_t inputs = visiblePinCount(node.inputPins) + visibleBoundaryPinCount(node.boundaryInputsForDraw());
    const std::size_t outputs = visiblePinCount(node.outputPins) + visibleBoundaryPinCount(node.boundaryOutputsForDraw());

    // drawDataAndExportedPins() uses one actual pin item per row and places the
    // cursor directly at the bottom of the longest column. There is no trailing
    // zero Dummy: its extra ItemSpacing created an unpainted strip below SOFA
    // proxies and therefore artificial gaps between consecutive tree nodes.
    double height = static_cast<double>(inouts) * mergedContextDataRowAdvance()
                    + static_cast<double>(std::max(inputs, outputs)) * mergedContextDataRowAdvance();
    const auto signalPins = node.resolvedSignalPins();
    height += static_cast<double>(internalSignalRowCount(signalPins))
              * internalSignalRowAdvance();
    return height;
}

bool socketAcceptedInProjection(BaseSocket* socket) {
    if (!socket || !socket->getConnectable()) return false;
    auto* owner = dynamic_cast<core::InternalDataOwner*>(socket->getConnectable());
    if (!owner) return true;
    return EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), classifyPin(owner));
}

float innerWidth(double outerWidth) {
    return static_cast<float>(geometry::contentExtent(outerWidth, size_padding_x()));
}

template<class Iterable>
std::size_t iterableSize(Iterable&& iterable) {
    std::size_t result = 0;
    for ([[maybe_unused]] auto* value : iterable)
        ++result;
    return result;
}

const char* signalRole(core::SignalContainer* owner, core::BaseInternalSignal* signal) {
    if (!owner || !signal) return "signal";
    if (auto* connectable = dynamic_cast<core::BaseConnectable*>(owner)) {
        if (signal == &connectable->signal_connection) return "connection";
        if (signal == &connectable->signal_disconnection) return "disconnection";
    }
    if (auto* data = dynamic_cast<core::BaseDataSignal*>(owner)) {
        if (signal == &data->signal_modification) return "modification";
        if (signal == &data->signal_validation) return "validation";
        if (signal == &data->signal_invalidation) return "invalidation";
    }
    return "signal";
}

void drawSignalActivity(core::SignalContainer* container) {
    if (!container) return;
    ImGui::SeparatorText("Internal signals");
    for (auto* signal : container->getSignals()) {
        const char* role = signalRole(container, signal);
        ImGui::Text("%s", role);
        ImGui::SameLine();
        ImGui::TextDisabled("(%s)", core::helper::NameDecoder::decodeFullName(signal->getSignalTypeInfo()).c_str());
        bool any = false;
        for (auto* requirement : signal->getInstalledRequirements()) {
            any = true;
            ImGui::Text(" - requirement -> %s", requirement->getTask()->getName());
            ImGui::TextDisabled("   %s", requirement->toString().c_str());
        }
        for (auto* input : signal->getInstalledInputs()) {
            any = true;
            ImGui::Text(" - triggers -> %s", input->getTask()->getName());
            ImGui::TextDisabled("   %s", input->toString().c_str());
        }
        for (auto* callback : signal->getInstalledCallbacks()) {
            any = true;
            ImGui::Text(" - callback -> %s", core::helper::NameDecoder::decodeFullName(typeid(*callback)).c_str());
        }
        if (!any) ImGui::TextDisabled(" - no listener");
    }
}

void drawOneSignalActivity(core::SignalContainer* container, core::BaseInternalSignal* signal) {
    if (!container || !signal) return;
    ImGui::Text("%s", signalRole(container, signal));
    ImGui::SameLine();
    ImGui::TextDisabled("(%s)",
        core::helper::NameDecoder::decodeFullName(signal->getSignalTypeInfo()).c_str());

    bool any = false;
    for (auto* requirement : signal->getInstalledRequirements()) {
        any = true;
        ImGui::Text("requirement -> %s", requirement->getTask()->getName());
        ImGui::TextDisabled("  %s", requirement->toString().c_str());
    }
    for (auto* input : signal->getInstalledInputs()) {
        any = true;
        ImGui::Text("trigger -> %s", input->getTask()->getName());
        ImGui::TextDisabled("  %s", input->toString().c_str());
    }
    for (auto* callback : signal->getInstalledCallbacks()) {
        any = true;
        ImGui::Text("callback -> %s",
            core::helper::NameDecoder::decodeFullName(typeid(*callback)).c_str());
    }
    if (!any) ImGui::TextDisabled("no listener");
}

float drawListenerPin(BaseNodeViewer* view, core::Allocator* listener,
                      const char* label, float width) {
    if (!view || !listener) return 0.0f;
    const float boundedWidth = std::max(1.0f, width);
    const ImVec2 textSize = ImGui::CalcTextSize(label ? label : "");
    const ImVec2 origin = ImGui::GetCursorPos();
    const ed::PinId pinId(listener);

    if (view->registerPinId(pinId)) {
        ed::BeginPin(pinId, ed::PinKind::Input);
        const ImVec2 screen = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
        const ImRect rect(screen, screen + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
        PinIcon::drawFlow(ImGui::GetWindowDrawList(), rect, false,
                          type_to_color(typeid(*listener), VALID_ALPHA), INPUT);
        ed::EndPin();
    } else {
        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    }

    ImGui::SetCursorPos(ImVec2(origin.x + PIN_ICON_SIZE,
                               origin.y + (PIN_ICON_SIZE - textSize.y) * 0.5f));
    ImGui::TextUnformatted(label ? label : "");
    if (ed::GetHoveredPin() == pinId || ImGui::IsItemHovered()) {
        view->draw_tool_tip(listener, [listener]() {
            if (auto* input = dynamic_cast<core::BaseTaskInput*>(listener)) {
                ImGui::TextUnformatted(input->toString().c_str());
                if (input->getTask()) ImGui::Text("Task: %s", input->getTask()->getName());
            } else if (auto* requirement = dynamic_cast<core::BaseTaskRequirement*>(listener)) {
                ImGui::TextUnformatted(requirement->toString().c_str());
                if (requirement->getTask()) ImGui::Text("Task: %s", requirement->getTask()->getName());
            }
        });
    }
    ImGui::SetCursorPosY(std::max(ImGui::GetCursorPosY(), origin.y + PIN_ICON_SIZE));
    ImGui::Dummy(ImVec2(0, 0));
    return std::min(boundedWidth, textSize.x + PIN_ICON_SIZE);
}

void drawAllocatorDependencies(core::Allocator* allocator) {
    auto& map = core::RootContext::getRootContext()->getAllocatorMap();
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

// Resolve pin ownership from the transient frame. Both SOFA proxy endpoints
// and ordinary task/data pins must keep their owning node expanded on drag.
bool childOwnsPin(const FrameNode& node, ed::PinId id) {
    if (!id) return false;
    auto matches = [id](const FramePin* pin) {
        if (!pin) return false;
        if ((pin->inputSocket && pin->inputSocket->getId() == id)
            || (pin->outputSocket && pin->outputSocket->getId() == id))
            return true;
        if (pin->externalGui) {
            const auto* inside = pin->externalGui->getInternalSocket();
            const auto* outside = pin->externalGui->getExternalSocket();
            if ((inside && inside->getId() == id)
                || (outside && outside->getId() == id))
                return true;
        }
        return false;
    };
    auto matchMember = [&](const FramePin* pin) {
        if (matches(pin)) return true;
        if (!pin) return false;
        for (const FramePin* input : pin->taskInputs)
            if (matches(input)) return true;
        for (const FramePin* output : pin->taskOutputs)
            if (matches(output)) return true;
        return false;
    };
    for (const FramePin* pin : node.pins)
        if (matchMember(pin)) return true;
    for (const FramePin* pin : node.headerPins)
        if (matchMember(pin)) return true;
    if (matchMember(node.interfacePin)) return true;
    for (const FramePin* pin : node.boundaryInputsForDraw())
        if (matchMember(pin)) return true;
    for (const FramePin* pin : node.boundaryOutputsForDraw())
        if (matchMember(pin)) return true;
    return false;
}

// Same ownership as childOwnsPin(), collected once for a node: the ids of
// every socket childOwnsPin() would match (Lilian, 17/11/2026: avoids
// walking the pins of the node for every link of the graph, every frame).
std::unordered_set<std::uintptr_t> ownedPinIds(const FrameNode& node) {
    std::unordered_set<std::uintptr_t> ids;
    auto add = [&](const BaseSocket* socket) { if (socket && socket->getId()) ids.insert(socket->getId().Get()); };
    auto addPin = [&](const FramePin* pin) {
        if (!pin) return;
        add(pin->inputSocket);
        add(pin->outputSocket);
        if (pin->externalGui) {
            add(pin->externalGui->getInternalSocket());
            add(pin->externalGui->getExternalSocket());
        }
    };
    auto addMember = [&](const FramePin* pin) {
        addPin(pin);
        if (!pin) return;
        for (const FramePin* input : pin->taskInputs) addPin(input);
        for (const FramePin* output : pin->taskOutputs) addPin(output);
    };
    for (const FramePin* pin : node.pins) addMember(pin);
    for (const FramePin* pin : node.headerPins) addMember(pin);
    addMember(node.interfacePin);
    for (const FramePin* pin : node.boundaryInputsForDraw()) addMember(pin);
    for (const FramePin* pin : node.boundaryOutputsForDraw()) addMember(pin);
    return ids;
}

// Keep the real child's socket visible when it is exported to its parent
// OR when a visible link crosses the parent's boundary. The second case is
// essential for task/signal inputs like CG.solveSignal.request: their actual
// LinkGui can cross the CG boundary without a ProxyInputPin on CG.
// Never draw the parent's proxy on this child; draw its own BaseSocket icon.
std::vector<BaseSocket*> externallyConnectedChildSockets(const FrameNode& child) {
    std::vector<BaseSocket*> result;
    if (!child.parent || !child.gui) return result;
    std::unordered_set<core::BaseConnectable*> inputs, outputs;
    const auto collect = [&](const std::vector<FramePin*>& proxies) {
        for (const FramePin* pin : proxies) {
            if (!pin || !pin->externalGui || pin->multiplexMember
                || pin->externalGui->iconKind() != BaseExternalNodePin::IconKind::Proxy
                || !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain))
                continue;
            core::BaseConnectable* original = pin->externalGui->getConnectable();
            // An exported pin may reference another proxy. Compare the final
            // original endpoint, never an intermediate proxy in the chain.
            std::unordered_set<core::BaseConnectable*> visited;
            while (auto* proxy = dynamic_cast<core::BaseProxy*>(original)) {
                if (!visited.insert(original).second) { original = nullptr; break; }
                original = proxy->getConnectable();
            }
            if (!original) continue;
            if (pin->gui && pin->gui->getPinType() == NodePinGui::PIN_INPUT)
                inputs.insert(original);
            else if (pin->gui && pin->gui->getPinType() == NodePinGui::PIN_OUTPUT)
                outputs.insert(original);
        }
    };
    // A child's public pin may be exported by any enclosing context. In
    // particular, a SofaObject's real data can be exported by SofaRoot,
    // several presentation levels above its immediate SofaNode parent.
    // Collecting only the immediate parent hides the real diamond and causes
    // the cable to terminate on the nearest aggregate instead.
    for (const FrameNode* ancestor = child.parent; ancestor; ancestor = ancestor->parent) {
        collect(ancestor->contextInputs);
        collect(ancestor->contextOutputs);
        collect(ancestor->hiddenSofaInputProxies);
        collect(ancestor->hiddenSofaOutputProxies);
        collect(ancestor->sofaGraphInputProxies);
        collect(ancestor->sofaGraphOutputProxies);
    }

    std::unordered_set<BaseSocket*> seen;
    auto append = [&](FramePin* pin) {
        if (!pin || !pin->gui || pin->externalGui
            || !NodeEditor::accepts(pin->gui)
            || !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain))
            return;
        auto record = [&](BaseSocket* socket,
                          const std::unordered_set<core::BaseConnectable*>& exported) {
            if (socket && exported.count(socket->getConnectable())
                && seen.insert(socket).second)
                result.push_back(socket);
        };
        record(pin->inputSocket, inputs);
        record(pin->outputSocket, outputs);
    };
    for (FramePin* pin : child.directPins) append(pin);
    for (FramePin* pin : child.headerPins) append(pin);
    append(child.interfacePin);

    // Exported sockets are only one way a child connects outside its parent:
    // plain LinkGui edges can connect a task pin directly to another root.
    // Match the *exact* child socket PinId; a connected sibling within the
    // same parent must not make the socket permanently visible.
    if (child.graph) {
        // Some task/signal ports are registered as indirect FramePins and
        // legitimately have ownerNode == nullptr. Null is NOT evidence that
        // the other endpoint is outside the parent: treating it as external
        // made all internally linked task pins permanently visible.
        auto* parentContext = child.parent->model
            ? dynamic_cast<core::ContainerContext*>(child.parent->model)
            : nullptr;
        const auto outsideParent = [&](const FrameNode* peer, BaseSocket* peerSocket) {
            // An edge directly to the parent's public interface is an export.
            if (peer == child.parent) return true;
            // Resolved presentation hierarchy is the preferred authority.
            for (const FrameNode* node = peer; node; node = node->parent)
                if (node == child.parent) return false;

            // An indirect task pin can have no presentation owner at all.
            // Use its actual model owner/context, never the null FrameNode,
            // to distinguish a sibling under CG from LinearSystem outside CG.
            if (parentContext && peerSocket) {
                auto* connectable = peerSocket->getConnectable();
                auto* owner = connectable ? connectable->getConnectableOwner() : nullptr;
                auto* context = owner ? owner->getContainerContext() : nullptr;
                if (context) {
                    for (auto* current = context; current; current = current->getParent())
                        if (current == parentContext) return false;
                    return true;
                }
            }

            // If neither model nor presentation identifies the peer, keep
            // the pin compact. A known independent peer is external.
            return peer != nullptr;
        };
        // Cheap ownership test first, the projection test (dynamic casts) only
        // for the sockets of this child (Lilian, 17/11/2026).
        const std::unordered_set<std::uintptr_t> owned = ownedPinIds(child);
        const auto addCrossing = [&](BaseSocket* socket, BaseSocket* other,
                                     const FrameNode* peer) {
            if (socket && socket->getId() && owned.count(socket->getId().Get())
                && socketAcceptedInProjection(socket)
                && outsideParent(peer, other) && seen.insert(socket).second)
                result.push_back(socket);
        };
        for (const FrameLink* link : child.graph->links(NodeEditor::getActiveProjection())) {
            if (!link || !link->gui) continue;
            BaseSocket* input = link->gui->getInputSocket();
            BaseSocket* output = link->gui->getOutputSocket();
            addCrossing(input, output, link->output ? link->output->ownerNode : nullptr);
            addCrossing(output, input, link->input ? link->input->ownerNode : nullptr);
        }
    }
    return result;
}

// Compact tree rows reveal their available pins on selection, never on hover.
// Connected rows and the active drag source retain their real pin anchors.
bool childPinVisualsVisible(const FrameNode& node) {
    // The immediate parent controls pin-row presentation. A Graph displays
    // its children's normally visible pins permanently. A nested TreeView
    // keeps its own children compact, regardless of an outer Graph.
    if (node.detached || !node.parent) return true;
    // An opened context acts as the Graph canvas boundary even when its
    // persistent layout is TreeRoot. Do not modify that saved layout.
    const bool openedGraphRoot = node.graph &&
        (node.parent == node.graph->contextNode() ||
         node.parent == node.graph->focusedFrame());
    if (openedGraphRoot ||
        containerDrawingMode(node.parent->layout) == ContainerDrawingMode::Graph)
        return true;
    if (!node.gui) return true;
    // A connected component must retain its real interactive pins, even when
    // the mouse is elsewhere. Only unconnected rows use selection disclosure.
    if (node.graph && node.graph->hasVisibleConnections(&node)) return true;
    if (node.graph && childOwnsPin(node, node.graph->connectionGestureSource()))
        return true;
    const ed::NodeId id = node.frameId ? node.frameId : node.gui->getId();
    return ed::IsNodeSelected(id);
}

bool compactTreeHeader(const FrameNode& node) {
    if (node.detached) return false;
    if (node.layout == FrameNodeLayout::TreeRoot || node.layout == FrameNodeLayout::TreeBranch)
        return true;
    if (!node.parent) return node.layout == FrameNodeLayout::TreeLeaf;
    if (node.graph && (node.parent == node.graph->contextNode()
                      || node.parent == node.graph->focusedFrame())) return false;
    return containerDrawingMode(node.parent->layout) == ContainerDrawingMode::Preview;
}

bool headerShowsSubtitle(const FrameNode& node) {
    return !compactTreeHeader(node) || node.showCompactSubtitle;
}

struct ScopedCompactNodePadding {
    explicit ScopedCompactNodePadding(bool compact) : active(compact) {
        if (!active) return;
        ImVec4 padding = ed::GetStyle().NodePadding;
        padding.y = padding.w = 3.0f;
        ed::PushStyleVar(ed::StyleVar_NodePadding, padding);
    }
    void restore() {
        if (active) ed::PopStyleVar();
        active = false;
    }
    ~ScopedCompactNodePadding() { restore(); }
    bool active;
};

// Small, non-interactive header marks: circle = inputs, diamond = outputs.
// Filled means exported/connected outside the parent; hollow means available.
void drawCompactPinHints(const FrameNode& node, ImVec2 origin, float width, float height) {
    bool input = false, output = false, exportedInput = false, exportedOutput = false;
    const auto inspectSocket = [&](BaseSocket* socket) {
        if (!socket || !socketAcceptedInProjection(socket) || !socket->isVisible()) return;
        if (socket->type() == OUTPUT) output = true;
        else input = true;
    };
    std::function<void(const FramePin*)> inspect = [&](const FramePin* pin) {
        if (!pin || !isVisiblePin(pin)) return;
        inspectSocket(pin->inputSocket); inspectSocket(pin->outputSocket);
        if (pin->externalGui) {
            inspectSocket(pin->externalGui->getInternalSocket());
            inspectSocket(pin->externalGui->getExternalSocket());
        }
        for (auto* child : pin->taskInputs) inspect(child);
        for (auto* child : pin->taskOutputs) inspect(child);
    };
    for (auto* pin : node.directPins) inspect(pin);
    for (auto* pin : node.headerPins) inspect(pin);
    inspect(node.interfacePin);
    for (auto* pin : node.boundaryInputsForDraw()) inspect(pin);
    for (auto* pin : node.boundaryOutputsForDraw()) inspect(pin);
    if (internalSignalRowCount(node.resolvedSignalPins()) > 0) output = true;
    for (auto* socket : externallyConnectedChildSockets(node)) {
        if (socket->type() == OUTPUT) exportedOutput = output = true;
        else exportedInput = input = true;
    }
    auto* draw = ImGui::GetWindowDrawList();
    const ImU32 color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const float r = 3.0f;
    const float y = origin.y + std::min(height * 0.5f, ImGui::GetFrameHeight() * 0.5f);
    if (input) {
        const ImVec2 p(origin.x - r - 1.0f, y);
        if (exportedInput) draw->AddCircleFilled(p, r, color);
        else draw->AddCircle(p, r, color);
    }
    if (output) {
        const ImVec2 p(origin.x + width + r + 1.0f, y);
        if (exportedOutput) draw->AddQuadFilled(p+ImVec2(-r,0),p+ImVec2(0,-r),p+ImVec2(r,0),p+ImVec2(0,r),color);
        else draw->AddQuad(p+ImVec2(-r,0),p+ImVec2(0,-r),p+ImVec2(r,0),p+ImVec2(0,r),color);
    }
}

// Widget presentation follows the visible hierarchy, not merely a
// child's saved layout. TreeView containers and their rows never draw widgets.
bool widgetGraphPresentation(const FrameNode& node) {
    if (node.detached) return true;
    if (node.layout == FrameNodeLayout::TreeRoot ||
        node.layout == FrameNodeLayout::TreeBranch)
        return false;
    if (!node.parent) return true;
    const bool openedGraphRoot = node.graph &&
        (node.parent == node.graph->contextNode() ||
         node.parent == node.graph->focusedFrame());
    if (openedGraphRoot) return true;
    return containerDrawingMode(node.parent->layout) == ContainerDrawingMode::Graph;
}

struct ScopedChildPinVisuals {
    explicit ScopedChildPinVisuals(const FrameNode& node)
        : hidden(!childPinVisualsVisible(node)) {
        if (hidden) {
            const ImVec2 at = ImGui::GetCursorScreenPos();
            ImGui::PushClipRect(at, at, true);
        }
    }
    ~ScopedChildPinVisuals() {
        if (hidden) ImGui::PopClipRect();
    }
    bool hidden = false;
};

} // namespace

float FrameNode::drawHeader(BaseNodeViewer* view, float width,
                            bool* requestedExpanded,
                            bool* expansionControlHovered,
                            const char* titleOverride,
                            const char* subtitleOverride,
                            bool drawExpansion,
                            bool drawHeaderPins) const {
    // Header behavior is intentionally layout-independent. Layout code decides
    // only where this header is placed and how much width it receives. Pins,
    // title/subtitle and expansion interaction are always rendered here.
    const ImVec2 origin = ImGui::GetCursorPos();
    const ImVec2 screenOrigin = ImGui::GetCursorScreenPos();
    float headerPinBottom = origin.y;
    // Match measureCompactContentHeight(): absent/hidden header pins must not
    // reserve a 24 px pin row (plus disclosure offset) in a compact tree node.
    // Otherwise the tree stacks siblings using a height larger than the box
    // drawn at BeginNode(), leaving phantom gaps after folded SOFA branches.
    const bool hasVisibleHeaderPin =
        (interfacePin && isVisiblePin(interfacePin))
        || std::any_of(headerPins.begin(), headerPins.end(),
                       [this](const FramePin* pin) {
                           return pin && pin != interfacePin && isVisiblePin(pin);
                       });
    // Compact non-context children register their header sockets as tiny
    // link-only anchors below; do not keep invisible 24px header hitboxes.
    const bool compactHeader = parent && !contextCanvas && !widgetOpen()
                               && !childPinVisualsVisible(*this);
    if (compactHeader && compactTreeHeader(*this))
        drawCompactPinHints(*this, screenOrigin, width, ImGui::GetFrameHeight());
    if (drawHeaderPins && hasVisibleHeaderPin && !compactHeader) {
        ScopedChildPinVisuals pinVisuals(*this);
        // Keep connection pins visually separated from the disclosure arrows.
        // A small vertical offset is enough to avoid the "arrow glued to pin"
        // appearance without introducing a second full header row.
        const float pinYOffset = ((widget && widgetGraphPresentation(*this)) ||
                              (drawExpansion && expandable)) ? 16.0f : 0.0f;
        const ImVec2 pinOrigin(origin.x, origin.y + pinYOffset);
        ImGui::SetCursorPos(pinOrigin);
        for (FramePin* pin : headerPins) {
            if (!pin || pin == interfacePin || !isVisiblePin(pin)) continue;
            pin->draw(view, width);
        }
        ImGui::SetCursorPos(pinOrigin);

        if (interfacePin && isVisiblePin(interfacePin)) {
            // Header placement already right-aligns this socket. Pin GUI
            // configuration runs after the node GUI and can otherwise restore
            // OutputLabel, which right-aligns it a second time outside the box.
            interfacePin->layout = FramePinLayout::Interface;
            interfacePin->label.clear();
            ImGui::SetCursorPosX(pinOrigin.x + static_cast<float>(geometry::rightAlignedOffset(width, PIN_ICON_SIZE)));
            interfacePin->draw(view, width);
        }
        headerPinBottom = pinOrigin.y + PIN_ICON_SIZE;
        ImGui::SetCursorPos(origin);
    }

    float extra = 0.0f;

    // Widget preview has its own explicit disclosure arrow. Visibility is no
    // longer inferred from node height: a large node can keep its widget closed,
    // while opening the arrow guarantees a minimum preview area.
    if (widget && gui && widgetGraphPresentation(*this)) {
        ImGui::PushID(gui);
        auto [widgetIt, widgetInserted] = widgetOpenStates.try_emplace(gui);
        if (widgetInserted || widgetIt->second.guiLifetime.expired()) {
            widgetIt->second.guiLifetime = gui->popupLifetime();
            widgetIt->second.open = false;
        }
        const bool open = widgetIt->second.open;
        ImGui::ArrowButton("##widget", open ? ImGuiDir_Down : ImGuiDir_Right);
        const ImRect widgetRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        const bool widgetHovered = widgetRect.Contains(ImGui::GetMousePos());
        if (widgetHovered && expansionControlHovered) *expansionControlHovered = true;
        if (widgetHovered) ed::BlockInteractionsForCurrentFrame();
        if (widgetHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            widgetIt->second.open = !open;
        const float controlWidth = ImGui::GetItemRectSize().x + ImGui::GetStyle().ItemSpacing.x;
        ImGui::PopID();
        ImGui::SameLine();
        extra += controlWidth;
    }

    if (drawExpansion && expandable) {
        // The persistent GUI is the identity of the control. Do not include the
        // layout in the ImGui ID: changing layout must never create a different
        // expansion control or a different interaction path.
        ImGui::PushID(gui ? static_cast<const void*>(gui)
                          : static_cast<const void*>(this));

        const bool targetExpanded = !expanded;
        if (expanded)
            ImGui::ArrowButton("##expanded", ImGuiDir_Down);
        else
            ImGui::ArrowButton("##expanded", ImGuiDir_Right);

        const ImRect expansionRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        const bool mouseInsideExpansion = expansionRect.Contains(ImGui::GetMousePos());
        const bool clicked = mouseInsideExpansion
                             && ImGui::IsMouseClicked(ImGuiMouseButton_Left);

        if (expansionControlHovered && mouseInsideExpansion)
            *expansionControlHovered = true;
        if (mouseInsideExpansion) ed::BlockInteractionsForCurrentFrame();

        if (clicked) {
            if (requestedExpanded) {
                *requestedExpanded = targetExpanded;
            } else if (setExpanded) {
                setExpanded(targetExpanded);
            } else if (gui) {
                if (auto* expandableGui = dynamic_cast<ExpandableNodeGui*>(gui)) {
                    if (expandableGui->isExpanded() != targetExpanded) {
                        if (targetExpanded) expandableGui->expand();
                        else expandableGui->shrink();
                    }
                }
            }
        }

        const float controlWidth = ImGui::GetItemRectSize().x + ImGui::GetStyle().ItemSpacing.x;
        ImGui::PopID();
        ImGui::SameLine();
        extra += controlWidth;
    }

    const char* name = titleOverride ? titleOverride : title.c_str();
    const char* subname = subtitleOverride ? subtitleOverride :
        (headerShowsSubtitle(*this) ? subtitle.c_str() : "");
    const float nameWidth = ImGui::CalcTextSize(name ? name : "").x;
    const float subtitleWidth = (subname && *subname) ? ImGui::CalcTextSize(subname).x : 0.0f;
    const float x = ImGui::GetCursorPosX();
    const float titleX = x + (width - extra - nameWidth) * 0.5f;

    ImGui::SetCursorPosX(titleX);
    ImGui::TextUnformatted(name ? name : "");
    if (subname && *subname) {
        ImGui::SetCursorPosX(x + (width - extra - subtitleWidth) * 0.5f);
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextUnformatted(subname);
        ImGui::PopStyleColor();
    }

    // Pin glyphs may have been shifted down to clear disclosure arrows. Make
    // the header layout reserve that vertical extent as well.
    if (headerPinBottom > ImGui::GetCursorPosY()) {
        ImGui::SetCursorPosY(headerPinBottom);
        // Dear ImGui requires an item after SetCursorPos() when it advances a
        // parent boundary.  A zero-size item commits the cursor without adding
        // visible spacing.
        ImGui::Dummy(ImVec2(0, 0));
    }
    if (!compactHeader || headerShowsSubtitle(*this))
        ImGui::Dummy(ImVec2(0.0f, HEADER_VERTICAL_BREATHING_ROOM));

    return std::max(nameWidth, subtitleWidth) + extra + HEADER_HORIZONTAL_BREATHING_ROOM;
}

bool FrameNode::widgetOpen() const {
    if (!widget || !gui) return false;
    if (!widgetGraphPresentation(*this))
        return false;
    auto it = widgetOpenStates.find(gui);
    return it != widgetOpenStates.end()
        && !it->second.guiLifetime.expired() && it->second.open;
}

void FrameNode::drawInlineWidget(BaseNodeViewer* /*view*/, float width, float height) const {
    if (!widget || !widgetOpen() || width <= 4.0f || height <= 4.0f) return;
    const ImVec2 minScreen = ImGui::GetCursorScreenPos();
    const ImVec2 maxScreen = minScreen + ImVec2(width, height);

    // A clip rectangle only clips pixels: ImGui tables can still enlarge
    // the parent window's content bounds. Use a fixed child viewport so
    // widget content never participates in the enclosing node's sizing.
    // BeginChild and EndChild are paired while the node is still active.
    ImGui::PushID(widget);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoBackground |
                                   ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_HorizontalScrollbar;
    if (ImGui::BeginChild("##inline_widget_viewport", ImVec2(width, height), false, flags)) {
        ImGui::PushItemWidth(std::max(1.0f, ImGui::GetContentRegionAvail().x - 8.0f));
        widget->draw();
        ImGui::PopItemWidth();
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopID();

    if (ImRect(minScreen, maxScreen).Contains(ImGui::GetMousePos()))
        ed::BlockInteractionsForCurrentFrame();
}

void FrameNode::requestTooltip(BaseNodeViewer* view) const {
    if (!view || !model) return;
    auto* tooltipModel = model;
    core::Allocator* owner = tooltipOwner ? tooltipOwner : static_cast<core::Allocator*>(tooltipModel);
    if (!owner) return;
    view->draw_tool_tip(owner, [this, tooltipModel]() {
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 25.0f);
        ImGui::Text("Class: %s", core::helper::NameDecoder::decodeClassName(typeid(*tooltipModel)).c_str());
        ImGui::Text("Template: %s", core::helper::NameDecoder::decodeTemplateName(typeid(*tooltipModel)).c_str());
        ImGui::Text("Namespace: %s", core::helper::NameDecoder::decodeNamespaceName(typeid(*tooltipModel)).c_str());
        if (compactTreeHeader(*this))
            ImGui::TextUnformatted("Left circle: inputs. Right diamond: outputs.\nFilled: exposed outside the parent. Hollow: available.\nSelect this row to reveal its pins.");
        ImGui::Separator();
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextWrapped("%s", tooltipModel->getDescription());
        ImGui::PopStyleColor();
        if (!tooltipLines.empty()) ImGui::SeparatorText("Tasks");
        for (const std::string& line : tooltipLines) ImGui::TextWrapped("%s", line.c_str());
        for (core::SignalContainer* signals : tooltipSignals) FramePin::drawSignalInsight(signals);
        ImGui::PopTextWrapPos();
    });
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
        ImGui::SetCursorPosX(x + static_cast<float>(geometry::rightAlignedOffset(width, PIN_ICON_SIZE)));
        drawSocket(view, outputSocket);
        return PIN_ICON_SIZE;
    case FramePinLayout::InOutLabel:
        drawSocket(view, inputSocket);
        ImGui::SetCursorPos(ImVec2(x + (width - textSize.x) * 0.5f,
                                   y + (PIN_ICON_SIZE - textSize.y) * 0.5f));
        ImGui::TextUnformatted(label.c_str());
        ImGui::SameLine(0);
        ImGui::SetCursorPos(ImVec2(x + static_cast<float>(geometry::rightAlignedOffset(width, PIN_ICON_SIZE)), y));
        drawSocket(view, outputSocket);
        return textSize.x + PIN_ICON_SIZE;
    case FramePinLayout::InputLabel:
        drawSocket(view, inputSocket);
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (PIN_ICON_SIZE - textSize.y) * 0.5f);
        ImGui::TextUnformatted(label.c_str());
        return textSize.x + PIN_ICON_SIZE;
    case FramePinLayout::OutputLabel:
        ImGui::SetCursorPos(ImVec2(x + static_cast<float>(geometry::rightAlignedOffset(width, PIN_ICON_SIZE)) - textSize.x,
                                   y + (PIN_ICON_SIZE - textSize.y) * 0.5f));
        ImGui::TextUnformatted(label.c_str());
        ImGui::SetCursorPos(ImVec2(x + static_cast<float>(geometry::rightAlignedOffset(width, PIN_ICON_SIZE)), y));
        drawSocket(view, outputSocket);
        return textSize.x + PIN_ICON_SIZE;
    case FramePinLayout::OutputOnly:
        ImGui::SetCursorPosX(x + static_cast<float>(geometry::rightAlignedOffset(width, PIN_ICON_SIZE)));
        drawSocket(view, outputSocket);
        return PIN_ICON_SIZE;
    case FramePinLayout::External: {
        // The two exported sockets overlap by half an icon. Align the complete
        // 1.5-icon glyph, not only its first half, or the external socket of a
        // closed block protrudes past the node's right edge.
        const float exportedWidth = PIN_ICON_SIZE * 1.5f;
        const ImVec2 position = ImGui::GetCursorPos() +
                                ImVec2(gui && gui->getPinType() == NodePinGui::PIN_OUTPUT
                                           ? std::max(0.0f, static_cast<float>(geometry::rightAlignedOffset(width, exportedWidth))) : 0.0f, 0);
        ImGui::SetCursorPos(position);
        drawExternalIcon(externalGui);
        ImGui::SetCursorPos(position);
        if (gui && gui->getPinType() == NodePinGui::PIN_OUTPUT) {
            drawExportedSocket(view, externalGui->getInternalSocket(), externalGui->internal_PinSide());
            drawExternalTooltip(view, externalGui);
            ImGui::SetCursorPos(position + ImVec2(PIN_ICON_SIZE * 0.5f, 0));
            drawExportedSocket(view, externalGui->getExternalSocket(), externalGui->external_PinSide());
        } else {
            drawExportedSocket(view, externalGui->getExternalSocket(), externalGui->external_PinSide());
            drawExternalTooltip(view, externalGui);
            ImGui::SetCursorPos(position + ImVec2(PIN_ICON_SIZE * 0.5f, 0));
            drawExportedSocket(view, externalGui->getInternalSocket(), externalGui->internal_PinSide());
        }
        drawExternalTooltip(view, externalGui);
        return exportedWidth;
    }
    case FramePinLayout::Task: {
        const ImVec2 taskTextSize = ImGui::CalcTextSize(label.c_str());
        const float nameWidth = taskTextSize.x;
        const float hitWidth = nameWidth + 12.0f;
        const float hitHeight = std::max(ImGui::GetFrameHeight(), taskTextSize.y + 6.0f);
        ImGui::PushID(task ? static_cast<const void*>(task) : static_cast<const void*>(this));
        ImGui::SetCursorPosX(x + std::max(0.0f, (width - hitWidth) * 0.5f));
        ImGui::InvisibleButton("##task_hover", ImVec2(hitWidth, hitHeight));
        const ImRect taskRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
        const bool taskHovered = ImGui::IsItemHovered() || taskRect.Contains(ImGui::GetMousePos());
        if (taskHovered && ImGui::IsMouseReleased(ImGuiMouseButton_Right) && ownerNode)
            view->requestTaskContextMenu(ownerNode->model, label);
        if (taskHovered) {
            ImVec4 hover = ed::GetStyle().Colors[ed::StyleColor_SelNodeBorder];
            hover.w = 0.30f;
            ImGui::GetWindowDrawList()->AddRectFilled(
                taskRect.Min, taskRect.Max, ImGui::GetColorU32(hover), 3.0f);
            // A task row is more specific than the generic node tooltip, but
            // it must not block node selection/dragging (SimpleTaskNode is often
            // nothing more than this row). Tooltip priority alone owns hover.
            taskTooltipClaimed = true;
            if (task) view->draw_tool_tip(task, [task = task]() {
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
            }, 100);
        }
        const ImU32 taskColor = ImGui::GetColorU32(!task || task->isTaskValid()
            ? ImVec4(0.25f, 0.90f, 0.35f, 1.0f)
            : ImVec4(0.95f, 0.28f, 0.28f, 1.0f));
        ImGui::GetWindowDrawList()->AddText(
            ImVec2(taskRect.GetCenter().x - nameWidth * 0.5f,
                   taskRect.GetCenter().y - taskTextSize.y * 0.5f),
            taskColor, label.c_str());
        ImGui::PopID();
        const float childrenY = ImGui::GetCursorPosY();
        ImGui::Dummy(ImVec2(0, 0));
        float inputWidth = 0, outputWidth = 0;
        for (FramePin* child : taskInputs)
            if (isVisiblePin(child))
                inputWidth = std::max(inputWidth, child->draw(view, width));

        // Generic task policies (OnModification, requirements, ...) are not
        // BaseConnectable objects and historically had no node-editor pin. In
        // the signal projection they receive a transient Flow input so the
        // exact internal data signal -> task relation can be drawn.
        if (task && NodeEditor::getActiveProjection() == GraphProjection::TaskFlow) {
            for (auto* input : task->get_inputs()) {
                if (!input || dynamic_cast<core::TaskInput_BaseConnectable*>(input)) continue;
                inputWidth = std::max(inputWidth,
                    drawListenerPin(view, input, input->getName(), static_cast<float>(width)));
            }
            for (auto* requirement : task->get_requirements()) {
                if (!requirement) continue;
                inputWidth = std::max(inputWidth,
                    drawListenerPin(view, requirement, "requirement", static_cast<float>(width)));
            }
        }

        const float inputBottom = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(childrenY); ImGui::Dummy(ImVec2(0, 0));
        for (FramePin* child : taskOutputs)
            if (isVisiblePin(child))
                outputWidth = std::max(outputWidth, child->draw(view, width));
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
    const bool accepted = socket && socketAcceptedInProjection(socket);
    const bool forceSignal = accepted
                             && NodeEditor::getActiveProjection() == GraphProjection::TaskFlow;
    if (!socket || !accepted || (!socket->isVisible() && !forceSignal)) {
        ImGui::Dummy(ImVec2(0, 0));
        return;
    }
    // the canvas cannot safely receive the same pin ID twice during one
    // frame. The guard turns a model/configuration error into a skipped pin
    // instead of a frozen canvas.
    if (!view->registerPinId(socket->getId())) {
        ImGui::Dummy(ImVec2(0, 0));
        socket->finishFrame();
        return;
    }
    // Paint in the owning node's visual channel instead of the pin overlay,
    // which is always composited above other node bodies regardless of Z.
    // Keep the same native PinId and exact interaction rectangle for links.
    const ImVec2 origin = ImGui::GetCursorPos();
    drawSocketIcon(*socket);
    ImGui::SetCursorPos(origin);
    ed::BeginPin(socket->getId(), socket->type() == OUTPUT ? ed::PinKind::Output : ed::PinKind::Input);
    ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    ed::EndPin();
    if (ed::GetHoveredPin() == socket->getId() || ImGui::IsItemHovered()) {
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

void FramePin::drawSocketMenuContents(BaseSocket* socket) {
    // The enclosing view owns the popup lifecycle.
    auto* output = dynamic_cast<SocketData_Out*>(socket);
    if (!output) return;
    ImGui::TextUnformatted(output->getOwner()->getName());
    ImGui::Separator();

    // Right-clicking a Data pin opens Pin Menu, not the node context menu.
    // Vector widgets must not derive their size from an auto-sizing popup:
    // popup width -> available widget width -> table width -> popup width
    // otherwise grows on every frame.
    if (auto* widget = get_widget(output->getOwner())) {
        const ImVec2 viewportSize(300.0f, 120.0f);
        if (ImGui::BeginChild("##pin_value_viewport", viewportSize,
                              ImGuiChildFlags_Borders,
                              ImGuiWindowFlags_HorizontalScrollbar)) {
            const ImVec2 available = ImGui::GetContentRegionAvail();
            widget->drawInRegion(std::max(1.0f, available.x),
                                 std::max(1.0f, available.y));
        }
        ImGui::EndChild();
    }
}

void FramePin::drawSocketMenu(BaseSocket* socket) {
    if (!socket || !ImGui::BeginPopup("Pin Menu")) return;
    drawSocketMenuContents(socket);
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

std::pair<bool, bool> socket_visual_state(const BaseSocket& socket) {
    bool fill = true;
    bool valid = true;

    if (auto* value = dynamic_cast<const SocketInterface*>(&socket)) {
        // DataInterface::updateDataValid() is intentionally not the interface
        // implementation's semantic validity. The exposed interface itself owns
        // that contract through isLocalValid().
        valid = value->getOwner()->isLocalValid();
        fill = valid;
    } else if (auto* value = dynamic_cast<const SocketData_InOut*>(&socket)) {
        fill = value->getOwner()->getLinked() != nullptr;
        valid = value->getOwner()->isValid();
    } else if (auto* value = dynamic_cast<const SocketData_In*>(&socket)) {
        fill = value->getOwner()->getLinked() != nullptr;
        valid = value->getOwner()->isValid();
    } else if (auto* value = dynamic_cast<const SocketData_Out*>(&socket)) {
        valid = value->getOwner()->isValid();
        fill = valid;
    } else if (auto* value = dynamic_cast<const SocketLink_In*>(&socket)) {
        fill = value->getOwner()->isConnected();
        valid = fill && value->getOwner()->getLinked()->isValid();
    } else if (auto* value = dynamic_cast<const SocketLink_Out*>(&socket)) {
        fill = value->getOwner()->isConnected();
        valid = fill && value->getOwner()->getLinked()->isValid();
    }

    socket.presentationState(valid, fill);

    return {valid, fill};
}

static void drawSocketIconGlyph(const BaseSocket& socket, ImDrawList* list,
                                 const ImRect& rect) {
    // Icon color encodes activity/validity while shape and direction encode
    // the socket contract. This helper paints only; the caller owns layout and
    // pin submission, so it is safe for screen-space context boundary overlays.
    const auto [valid, fill] = socket_visual_state(socket);

    // Invalid data are deliberately grey rather than merely hollow: validity is
    // then readable at a glance independently of type colour. Valid endpoints
    // retain the full type colour.
    const int alpha = valid ? VALID_ALPHA : INVALID_ALPHA;
    const ImColor color = valid
        ? socket_type_to_color(socket, VALID_ALPHA)
        : ImColor(128, 128, 128, alpha);
    const ImColor inner(32, 32, 32, alpha);
    switch (socket.iconKind()) {
    case SocketIconKind::CircleDiamond: PinIcon::drawCircleDiamand(list, rect, fill, color, socket.type(), inner); break;
    case SocketIconKind::Diamond: PinIcon::drawDiamond(list, rect, fill, color, socket.type(), inner); break;
    case SocketIconKind::Interface: PinIcon::drawInterface(list, rect, fill, color, inner); break;
    case SocketIconKind::Circle: PinIcon::drawCircle(list, rect, fill, color, socket.type(), inner); break;
    case SocketIconKind::Flow: PinIcon::drawFlow(list, rect, fill, color, socket.type(), inner); break;
    case SocketIconKind::Grid: PinIcon::drawGrid(list, rect, fill, color, socket.type(), inner); break;
    }
}

void FramePin::drawSocketIcon(const BaseSocket& socket) {
    const ImVec2 size(PIN_ICON_SIZE, PIN_ICON_SIZE);
    if (!ImGui::IsRectVisible(size)) {
        ImGui::Dummy(size);
        return;
    }
    const ImVec2 cursor = ImGui::GetCursorScreenPos();
    drawSocketIconGlyph(socket, ImGui::GetWindowDrawList(), ImRect(cursor, cursor + size));
    ImGui::Dummy(size);
}

float FramePin::drawGrouped(BaseNodeViewer* view, float width, bool input) const {
    // Collapsed contexts interleave ordinary data pins and exported boundary
    // pins in two aligned columns. This variant draws one boundary entry.
    if (!externalGui) return 0.f;
    const ImVec2 textSize = ImGui::CalcTextSize(externalGui->getInternalSocket()->getName());
    const ImVec2 origin = ImGui::GetCursorPos();
    const float labelY = (PIN_ICON_SIZE - textSize.y) * 0.5f;
    const float exportedWidth = PIN_ICON_SIZE * 1.5f;
    if (!input) {
        const float iconX = static_cast<float>(geometry::rightAlignedOffset(
            width, exportedWidth));
        ImGui::SetCursorPos(origin + ImVec2(
            std::max(0.0f, iconX - textSize.x), labelY));
        ImGui::Text("%s", externalGui->getInternalSocket()->getName());
        // Text submission changes the current line baseline. Restore the row
        // origin before drawing the 1.5-icon proxy or every output row drifts
        // down by labelY and eventually escapes the enclosing node.
        ImGui::SetCursorPos(origin + ImVec2(iconX, 0.0f));
    }
    draw(view, 0);
    if (input) {
        ImGui::SetCursorPos(origin + ImVec2(exportedWidth, labelY));
        ImGui::Text("%s", externalGui->getInternalSocket()->getName());
    }
    // Make the cursor advance identical to the preflight and dark-row
    // geometry, independently of which of the absolutely positioned items
    // happened to be submitted last.
    ImGui::SetCursorPosY(origin.y + static_cast<float>(mergedContextDataRowAdvance()));
    return textSize.x + exportedWidth + size_padding_x();
}

void FramePin::drawExpanded(BaseNodeViewer* view, float x, float y, float parentZ) const {
    // The transparent anchor owns the native routing pins, but its glyph is
    // rendered in its node channel and its Z follows the actual parent node.
    if (!externalGui || !view->registerNodeId(externalGui->getAnchorNodeId())) return;

    const bool output = gui && gui->getPinType() == NodePinGui::PIN_OUTPUT;
    constexpr float inset = 4.0f;
    const ImVec2 anchor(x + (output ? -inset : inset), y);

    ed::PushStyleColor(ed::StyleColor_NodeBorder, ImColor(0, 0, 0, 0));
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImColor(0, 0, 0, 0));
    ed::PushStyleColor(ed::StyleColor_GroupBorder, ImColor(0, 0, 0, 0));
    ed::PushStyleColor(ed::StyleColor_GroupBg, ImColor(0, 0, 0, 0));
    ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 0.0f);
    ed::PushStyleVar(ed::StyleVar_PinBorderWidth, 0.0f);
    ed::PushStyleVar(ed::StyleVar_NodePadding, ImVec4(0, 0, 0, 0));
    ed::SetNodeZPosition(externalGui->getAnchorNodeId(), parentZ + 0.25f);
    ed::SetNodePosition(externalGui->getAnchorNodeId(), anchor);
    ed::SetNodeSize(externalGui->getAnchorNodeId(), ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    ed::BeginNode(externalGui->getAnchorNodeId());

    // InternalSocket and ExternalSocket are distinct concrete pointer types.
    // Do not use ?: directly between them: Clang must find a common type for
    // the conditional expression before the result can be assigned to
    // BaseSocket*. Resolve the ordering explicitly instead.
    BaseSocket* first = nullptr;
    BaseSocket* second = nullptr;
    ed::PinKind firstKind = ed::PinKind::Input;
    ed::PinKind secondKind = ed::PinKind::Output;
    if (output) {
        first = externalGui->getInternalSocket();
        second = externalGui->getExternalSocket();
        firstKind = externalGui->internal_PinSide();
        secondKind = externalGui->external_PinSide();
    } else {
        first = externalGui->getExternalSocket();
        second = externalGui->getInternalSocket();
        firstKind = externalGui->external_PinSide();
        secondKind = externalGui->internal_PinSide();
    }

    const ImVec2 origin = ImGui::GetCursorPos();
    // Keep the icon in the anchor node's Z layer; native pin channels are
    // globally foreground and would show through a higher-Z SOFA peer.
    drawExternalIcon(externalGui);
    // The icon renderer paints in fixed screen pixels and never advances the
    // layout cursor. Keep the anchor's content extent independent of icon kind.
    ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    ImGui::SetCursorPos(origin);
    if (first && view->registerPinId(first->getId())) {
        ed::BeginPin(first->getId(), firstKind);
        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
        ed::EndPin();
    }

    // The internal/external halves get distinct pivots.  The internal half is
    // shifted a little toward the group interior, matching ordinary pin
    // centering while preserving the two routing endpoints.
    if (second && view->registerPinId(second->getId())) {
        const float dx = output ? PIN_ICON_SIZE * 0.35f : PIN_ICON_SIZE * 0.35f;
        ImGui::SetCursorPos(origin + ImVec2(dx, 0));
        ed::BeginPin(second->getId(), secondKind);
        ImGui::Dummy(ImVec2(PIN_ICON_SIZE * 0.30f, PIN_ICON_SIZE));
        ed::EndPin();
    }

    ed::EndNode();
    ed::PopStyleVar(3);
    ed::PopStyleColor(4);
}

void FramePin::drawExportedSocket(BaseNodeViewer* view, BaseSocket* socket, ed::PinKind kind) {
    // External pins own two sockets (inside/outside). Both IDs must be
    // submitted with the direction seen from the current context boundary.
    if (!socket || !view->registerPinId(socket->getId())) return;
    ed::BeginPin(socket->getId(), kind);
    ImGui::Dummy(ImVec2(PIN_ICON_SIZE * 0.5f, PIN_ICON_SIZE));
    ed::EndPin();
}

void FramePin::drawExternalIcon(BaseExternalNodePin* pin) {
    if (!pin) return;
    const ImVec2 size(PIN_ICON_SIZE, PIN_ICON_SIZE);
    if (!ImGui::IsRectVisible(size)) return;
    const ImVec2 cursor = ImGui::GetCursorScreenPos();
    drawExternalIcon(pin, ImGui::GetWindowDrawList(), ImRect(cursor, cursor + size));
}

void FramePin::drawExternalIcon(BaseExternalNodePin* pin, ImDrawList* drawList,
                               const ImRect& rect) {
    if (!pin || !drawList) return;
    // This overload deliberately has no current-window visibility test. It is
    // used by viewport overlays, which are rendered through the foreground
    // draw-list rather than the NodeView parent (the parent is composited below
    // the node-editor child window, so icons painted there can be hidden).
    if (pin->iconKind() == BaseExternalNodePin::IconKind::Proxy) {
        if (BaseSocket* socket = pin->realSocket()) {
            drawSocketIconGlyph(*socket, drawList, rect);
        } else {
            // A proxy may be visible before its target GUI socket has been
            // materialized in this projection. Keep its boundary glyph visible.
            const ImColor color = pin->typeColor(VALID_ALPHA);
            PinIcon::drawDiamond(drawList, rect, false, color,
                                 pin->external_type(), ImColor(32, 32, 32, VALID_ALPHA));
        }
        return;
    }
    const ImColor color = pin->typeColor(VALID_ALPHA);
    if (pin->iconKind() == BaseExternalNodePin::IconKind::MultiplexLink)
        PinIcon::drawMuxLink(drawList, rect, color, pin->external_type());
    else
        PinIcon::drawMuxSignal(drawList, rect, color, pin->external_type());
}

void FramePin::drawExternalTooltip(BaseNodeViewer* view, BaseExternalNodePin* pin) {
    // The icon is the hover target, but the diagnostic content is resolved
    // from the real socket by drawExternalInsight.
    if (!view || !pin || !ImGui::IsItemHovered()) return;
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

void FramePin::drawExternalMenuContents(BaseExternalNodePin* pin) {
    // The caller owns the popup, for both node and pin context actions.
    if (!pin) return;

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
}

void FramePin::drawExternalMenu(BaseExternalNodePin* pin) {
    if (!pin || !ImGui::BeginPopup("Pin Menu")) return;
    drawExternalMenuContents(pin);
    ImGui::EndPopup();
}

double FramePin::drawList(BaseNodeViewer* view, const std::vector<FramePin*>& pins, float width,
                          const std::vector<FramePin*>* signalPins, bool compactDataRows) {
    // Build directional buckets before drawing. Inputs and outputs share rows;
    // in/out values and tasks occupy full-width sections. Returning the widest
    // required row lets FrameNode update its persistent minimum size.
    std::vector<FramePin*> inouts, inputs, outputs, tasks;
    for (FramePin* pin : pins) {
        if (!isVisiblePin(pin)) continue;
        switch (pin->gui->getPinType()) {
        case NodePinGui::PIN_INOUT: inouts.push_back(pin); break;
        case NodePinGui::PIN_INPUT: inputs.push_back(pin); break;
        case NodePinGui::PIN_OUTPUT: outputs.push_back(pin); break;
        case NodePinGui::PIN_TASK: tasks.push_back(pin); break;
        }
    }
    float inWidth = 0, outWidth = 0, inoutWidth = 0, taskWidth = 0;
    const float dataRowHeight = compactDataRows
        ? static_cast<float>(mergedContextDataRowAdvance())
        : static_cast<float>(dataRowAdvance());
    if (!inouts.empty()) {
        ImGui::Dummy(ImVec2(0, 0));
        for (FramePin* pin : inouts) {
            drawDataRowBackground(width, dataRowHeight);
            inoutWidth = std::max(inoutWidth, pin->draw(view, width));
            if (!compactDataRows) ImGui::Dummy(ImVec2(0.0f, DATA_ROW_EXTRA_Y));
        }
    }
    if (!inputs.empty() || !outputs.empty()) {
        const float y = ImGui::GetCursorPosY();
        const float rowHeight = dataRowHeight;
        const std::size_t rowCount = std::max(inputs.size(), outputs.size());
        const ImVec2 bgStart = ImGui::GetCursorScreenPos();
        for (std::size_t row = 0; row < rowCount; ++row) {
            ImGui::SetCursorScreenPos(bgStart + ImVec2(0.0f, static_cast<float>(row) * rowHeight));
            drawDataRowBackground(width, rowHeight);
        }
        ImGui::SetCursorScreenPos(bgStart);
        ImGui::Dummy(ImVec2(0, 0));
        for (FramePin* pin : inputs) {
            inWidth = std::max(inWidth, pin->draw(view, width));
            if (!compactDataRows) ImGui::Dummy(ImVec2(0.0f, DATA_ROW_EXTRA_Y));
        }
        const float inputBottom = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(y); ImGui::Dummy(ImVec2(0, 0));
        for (FramePin* pin : outputs) {
            outWidth = std::max(outWidth, pin->draw(view, width));
            if (!compactDataRows) ImGui::Dummy(ImVec2(0.0f, DATA_ROW_EXTRA_Y));
        }
        ImGui::SetCursorPosY(std::max(inputBottom, ImGui::GetCursorPosY()));
        ImGui::Dummy(ImVec2(0, 0));
    }
    const auto& signalSources = signalPins ? *signalPins : pins;
    const float signalInsightWidth = static_cast<float>(drawInternalSignalList(view, signalSources, width));
    if (!tasks.empty()) {
        if (!inouts.empty() || !inputs.empty() || !outputs.empty() || signalInsightWidth > 0.0f)
            drawSectionSeparator(width);
        for (FramePin* pin : tasks) taskWidth = std::max(taskWidth, pin->draw(view, width));
    }
    // Reserve the directional column separation only when at least one
    // directional pin is actually visible. Previously an unconditional
    // 100-pixel contribution widened task-only and in/out-only nodes.
    // Keep a real gutter between the left input column and the right output
    // column.  One icon was enough mathematically, but makes opposite labels
    // visually run into one another on compact constraint nodes.
    const float directionalWidth = (!inputs.empty() || !outputs.empty())
        ? inWidth + outWidth + 48.f
        : 0.0f;
    return std::max({directionalWidth, inoutWidth, taskWidth, signalInsightWidth});
}

double FramePin::drawInternalSignalList(BaseNodeViewer* view, const std::vector<FramePin*>& pins, float width) {
    if (NodeEditor::getActiveProjection() != GraphProjection::TaskFlow) return 0.0;
    width = std::max(1.0f, width);
    std::unordered_set<core::SignalContainer*> seen;
    double requiredWidth = 0.0;

    for (FramePin* pin : pins) {
        if (!pin || !pin->model || !isInternalDataSignalSource(pin->model)) continue;
        auto* container = signalContainerFor(pin->model);
        if (!container || !seen.insert(container).second) continue;

        // Signal projection deliberately contains no data-row/icon.  The data
        // name is only a qualifier of each signal so identical roles remain
        // distinguishable (e.g. stiffness.modification vs force.modification).
        const char* ownerName = pin->gui ? pin->gui->getName() : nullptr;
        for (auto* signal : container->getSignals()) {
            if (!signalVisibleInProjection(signal)) continue;
            const char* role = signalRole(container, signal);
            std::string label;
            if (ownerName && *ownerName) {
                label += ownerName;
                label += ".";
            }
            label += role;

            const ImVec2 textSize = ImGui::CalcTextSize(label.c_str());
            const ImVec2 origin = ImGui::GetCursorPos();
            const float pinX = origin.x + static_cast<float>(
                geometry::rightAlignedOffset(width, PIN_ICON_SIZE));
            const float textX = std::max(origin.x, pinX - textSize.x);
            ImGui::SetCursorPos(ImVec2(textX, origin.y + (PIN_ICON_SIZE - textSize.y) * 0.5f));
            ImGui::TextUnformatted(label.c_str());
            const bool labelHovered = ImGui::IsItemHovered();

            ImGui::SetCursorPos(ImVec2(pinX, origin.y));
            const ed::PinId id(signal);
            bool iconHovered = false;
            if (view->registerPinId(id)) {
                ed::BeginPin(id, ed::PinKind::Output);
                const ImVec2 screen = ImGui::GetCursorScreenPos();
                ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
                const ImRect rect(screen, screen + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
                PinIcon::drawFlow(ImGui::GetWindowDrawList(), rect, false,
                                  type_to_color(signal->getSignalTypeInfo(), VALID_ALPHA), OUTPUT);
                ed::EndPin();
                iconHovered = ed::GetHoveredPin() == id || ImGui::IsItemHovered();
            } else {
                ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
            }

            if (labelHovered || iconHovered) {
                view->draw_tool_tip(signal, [container, signal]() {
                    drawOneSignalActivity(container, signal);
                });
            }
            ImGui::SetCursorPosY(std::max(ImGui::GetCursorPosY(), origin.y + PIN_ICON_SIZE));
            ImGui::Dummy(ImVec2(0, 0));
            requiredWidth = std::max(requiredWidth,
                                     static_cast<double>(textSize.x + PIN_ICON_SIZE));
        }
    }
    return requiredWidth;
}

void FramePin::collectLinks(std::unordered_set<LinkGui*>& links) const {
    // The set deduplicates links reachable through both endpoint pins.
    if (gui) gui->get_links(links);
}

double FrameNode::drawPins(BaseNodeViewer* view, bool tasks) const {
    ScopedChildPinVisuals pinVisuals(*this);
    // Context drawing requests data and task sections independently so a
    // separator can be placed exactly between non-empty sections.
    std::vector<FramePin*> selected;
    auto const& source = tasks ? taskPins : directPins;
    for (FramePin* pin : source) {
        if (!pin || !pin->gui) continue;
        bool task = pin->gui->getPinType() == NodePinGui::PIN_TASK;
        if (task == tasks) selected.push_back(pin);
    }
    // Use the rectangle resolved for this frame, not persistent p_size.  A
    // collapsed context deliberately keeps p_size for its future expanded
    // geometry and may therefore have p_size==0 while still being visible.
    const float currentWidth = ed::GetNodeSize(gui->getId()).x;
    if (tasks) return FramePin::drawList(view, selected, innerWidth(currentWidth));
    const auto signalPins = resolvedSignalPins();
    return FramePin::drawList(view, selected, innerWidth(currentWidth), &signalPins);
}

double FrameNode::drawDataAndExportedPins(BaseNodeViewer* view, float width) const {
    ScopedChildPinVisuals pinVisuals(*this);
    // Collapsed contexts merge local data rows with their exported boundary
    // rows. Always apply one shared predicate to label and socket: drawing an
    // invisible FramePin would leave orphan text because drawSocket hides only
    // the socket itself.
    width = std::max(1.0f, width);
    float inWidth = 0, outWidth = 0, inoutWidth = 0;
    const float mergedRowHeight = static_cast<float>(mergedContextDataRowAdvance());
    for (FramePin* pin : inoutPins)
        if (isVisiblePin(pin)) {
            drawDataRowBackground(width, mergedRowHeight);
            inoutWidth = std::max(inoutWidth, pin->draw(view, width));
        }
    float y = ImGui::GetCursorPosY();
    const std::size_t inputRows = std::count_if(inputPins.begin(), inputPins.end(), [](FramePin* p){ return isVisiblePin(p); })
                                + std::count_if(boundaryInputsForDraw().begin(), boundaryInputsForDraw().end(), [](FramePin* p){ return p && !p->multiplexMember && isVisiblePin(p); });
    const std::size_t outputRows = std::count_if(outputPins.begin(), outputPins.end(), [](FramePin* p){ return isVisiblePin(p); })
                                 + std::count_if(boundaryOutputsForDraw().begin(), boundaryOutputsForDraw().end(), [](FramePin* p){ return p && !p->multiplexMember && isVisiblePin(p); });
    const float rowHeight = mergedRowHeight;
    const ImVec2 bgStart = ImGui::GetCursorScreenPos();
    for (std::size_t row = 0; row < std::max(inputRows, outputRows); ++row) {
        ImGui::SetCursorScreenPos(bgStart + ImVec2(0.0f, static_cast<float>(row) * rowHeight));
        drawDataRowBackground(width, rowHeight);
    }
    ImGui::SetCursorScreenPos(bgStart);
    for (FramePin* pin : inputPins)
        if (isVisiblePin(pin))
            inWidth = std::max(inWidth, pin->draw(view, width));
    for (FramePin* pin : boundaryInputsForDraw())
        if (!pin->multiplexMember && isVisiblePin(pin))
            inWidth = std::max(inWidth, pin->drawGrouped(view, 0, true));
    float inputBottom = ImGui::GetCursorPosY();
    ImGui::SetCursorPosY(y);
    for (FramePin* pin : outputPins)
        if (isVisiblePin(pin))
            outWidth = std::max(outWidth, pin->draw(view, width));
    for (FramePin* pin : boundaryOutputsForDraw())
        if (!pin->multiplexMember && isVisiblePin(pin))
            outWidth = std::max(outWidth, pin->drawGrouped(view, width, false));
    // Both columns have already submitted real pin/text items, hence ImGui's
    // content bounds are committed. Stop exactly at the tallest column;
    // Dummy(0,0) would append ItemSpacing.y outside the painted row.
    ImGui::SetCursorPosY(std::max(inputBottom, ImGui::GetCursorPosY()));
    // Match FramePin::drawList() and measureTreeContentWidth():
    // Directional pins reserve a 48-pixel gutter. Keep this in sync with
    // drawList() and measureTreeContentWidth() so compact nodes do not grow
    // on every rendered frame.
    const double directionalWidth = (inWidth > 0.0f || outWidth > 0.0f)
        ? static_cast<double>(inWidth + outWidth + 48.0f)
        : 0.0;
    double required = std::max<double>(inoutWidth, directionalWidth);
    if (NodeEditor::getActiveProjection() == GraphProjection::TaskFlow) {
        const auto signalPins = resolvedSignalPins();
        required = std::max(required, FramePin::drawInternalSignalList(view, signalPins, width));
    }
    return required;
}

void FrameNode::drawChildren(BaseNodeViewer* view, Vec2d offset) const {
    // ChildCanvas uses a two-pass detach policy, mirroring drawTreeRoot():
    //   1. attached children are drawn normally and detached children leave a
    //      non-movable [DETACHED] placeholder in their original relative slot;
    //   2. detached real nodes are drawn at their persistent absolute canvas
    //      position, independently of the parent context.
    //
    // This distinction matters because an attached ChildCanvas child stores a
    // relative p_position, whereas a detached/free node must store an absolute
    // canvas position. The placement cache above preserves both coordinates.
    const float z = ed::GetNodeZPosition(gui->getId());
    const Vec4f parentColor = resolveColor ? resolveColor(view) : Vec4f(0.3f, 0.3f, 0.3f, 1.f);

    // Draw children in backend z-order as well. Selecting an internal node
    // can therefore bring it (and, through root ordering, its containing block)
    // visually in front instead of only changing hit-test priority.
    std::vector<FrameNode*> orderedChildren = children;
    std::stable_sort(orderedChildren.begin(), orderedChildren.end(), [](FrameNode* a, FrameNode* b) {
        const float za = (a && a->gui) ? ed::GetNodeZPosition(a->gui->getId()) : 0.0f;
        const float zb = (b && b->gui) ? ed::GetNodeZPosition(b->gui->getId()) : 0.0f;
        return za < zb;
    });

    // First pass: normal children + structural placeholders.
    for (FrameNode* child : orderedChildren) {
        if (!child || !child->gui) continue;
        if (!child->gui->p_visible.getValue()) continue;
        if (!EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), child->domain)) continue;
        if (child->floatingGroupDrag) continue;

        if (!child->detached) {
            // If this child was detached during a previous frame, attaching it
            // restores the original relative slot rather than keeping the free
            // absolute position it acquired while detached.
            restoreAttachedCanvasPlacement(child);

            // Retain the native front/back ordering after the initial
            // child-above-parent constraint. Never demote a selected child.
            if (ed::GetNodeZPosition(child->gui->getId()) <= z)
                ed::SetNodeZPosition(child->gui->getId(), z + 1.0f);
            ed::PushStyleColor(ed::StyleColor_NodeBorder,
                               ImVec4(parentColor[0], parentColor[1], parentColor[2], 255));
            ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 3);
            if (child->translatePersistent) child->translatePersistent(offset);
            child->draw(view);
            if (child->translatePersistent) child->translatePersistent(-offset);
            ed::PopStyleColor();
            ed::PopStyleVar();
            continue;
        }

        DetachedCanvasPlacement& placement = ensureDetachedCanvasPlacement(child);

        // On the first detached ChildCanvas frame p_position is still relative
        // to the parent. Convert it once to the absolute coordinate system used
        // by the standalone real node. Subsequent drags then update that free
        // absolute position directly through NodeView::processActions().
        if (!placement.freePositionIsAbsolute) {
            child->gui->setPosition(placement.attachedRelativePosition + offset);
            placement.freePositionIsAbsolute = true;
        }

        if (!child->placeholderId || !view->registerNodeId(child->placeholderId))
            continue;

        const Vec2d placeholderPosition = placement.attachedRelativePosition + offset;
        const Vec4f childColor = child->resolveColor
                                     ? child->resolveColor(view)
                                     : Vec4f(0.3f, 0.3f, 0.3f, 1.f);
        const double placeholderWidth = std::max(80.0, child->measureTreeContentWidth());

        ed::SetNodeZPosition(child->placeholderId, z + 1);
        ed::PushStyleColor(ed::StyleColor_NodeBg,
                           ImVec4(childColor[0], childColor[1], childColor[2], childColor[3]));
        ed::SetNodePosition(child->placeholderId,
                            ImVec2(static_cast<float>(placeholderPosition[0]),
                                   static_cast<float>(placeholderPosition[1])));
        // A detached SOFA placeholder is a normal z-ordered visual: give
        // BeginNode its header rectangle instead of using the fallback
        // background channel at EndNode.
        const float placeholderHeight = static_cast<float>(std::max(
            40.0, static_cast<double>(ImGui::GetFrameHeight()
                 + ImGui::GetTextLineHeightWithSpacing()
                 + size_padding_y() + HEADER_VERTICAL_BREATHING_ROOM)));
        ed::SetNodeSize(child->placeholderId, ImVec2(
            static_cast<float>(placeholderWidth + size_padding_x()),
            placeholderHeight));
        ed::BeginNode(child->placeholderId);
        ImGui::Dummy(ImVec2(static_cast<float>(placeholderWidth), 0.0f));
        child->drawHeader(view, static_cast<float>(placeholderWidth),
                          nullptr, nullptr, nullptr, "[DETACHED]", false, false);
        ed::EndNode();
        ed::PopStyleColor();
    }

    // Second pass: real detached nodes are deliberately outside the parent's
    // temporary offset/border scope, exactly like drawDetachedItems() in Tree.
    for (FrameNode* child : orderedChildren) {
        if (!child || !child->gui || !child->detached) continue;
        if (!child->gui->p_visible.getValue()) continue;
        if (!EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), child->domain)) continue;

        // The first pass normally initializes this state. Keep the second pass
        // robust if a placeholder could not be registered for this frame.
        DetachedCanvasPlacement& placement = ensureDetachedCanvasPlacement(child);
        if (!placement.freePositionIsAbsolute) {
            child->gui->setPosition(placement.attachedRelativePosition + offset);
            placement.freePositionIsAbsolute = true;
        }

        if (ed::GetNodeZPosition(child->gui->getId()) <= z)
            ed::SetNodeZPosition(child->gui->getId(), z + 2.0f);
        child->draw(view);
    }
}
void FrameNode::drawExportedPins(BaseNodeViewer* view) const {
    // Expanded boundary pins are positioned in canvas coordinates alongside
    // the context background, not in the node header's local ImGui flow.
    //
    // IMPORTANT: anchor them inside the *content* box.  The previous code used
    // `position + totalPadding + outerWidth`, which placed right-side anchors
    // beyond the context node. the historical canvas then included those anchors in
    // the group bounds, the persisted width grew, and the next frame moved the
    // anchors even farther right: an unbounded frame-to-frame feedback loop.
    const Vec2d position = gui->p_position.getValue();
    const double outerWidth = gui->p_size.getValue()[0];
    const ImVec4 padding = ed::GetStyle().NodePadding;
    const double contentWidth = geometry::contentExtent(
        outerWidth, static_cast<double>(padding.x + padding.z));
    const double left = position[0] + padding.x;
    const double y0 = position[1] + gui->m_header_size[1] + 5.0;
    // Anchor glyphs are normal pin-sized entries slightly inside each group
    // edge.  They no longer reserve a fake 55 px mini-node width.
    const double right = left + geometry::rightAlignedOffset(contentWidth, PIN_ICON_SIZE);

    Vec2d input{left, y0}, output{right, y0};
    const float parentZ = ed::GetNodeZPosition(gui->getId());
    for (FramePin* pin : boundaryInputsForDraw())
        if (!pin->multiplexMember && EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain)) {
            pin->drawExpanded(view, input[0], input[1], parentZ);
            input[1] += 25;
        }
    for (FramePin* pin : boundaryOutputsForDraw())
        if (!pin->multiplexMember && EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain)) {
            pin->drawExpanded(view, output[0], output[1], parentZ);
            output[1] += 25;
        }
}

void FrameNode::drawBoundaryIcons(BaseNodeViewer* view, ImVec2 position, bool inputs) const {
    // Boundary icons live in an overlay child window. They are visual hover
    // targets; invisible anchor nodes below provide the actual editor pins.
    // Preserve the host cursor: these are absolute overlay placements and some
    // icon kinds draw only into ImDrawList. Leaving the cursor at the overlay
    // coordinate makes recent ImGui versions report that SetCursorScreenPos()
    // extended the window without a submitted item.
    const ImVec2 savedCursorScreen = ImGui::GetCursorScreenPos();
    auto const& boundary = inputs ? boundaryInputsForDraw() : boundaryOutputsForDraw();
    // The NodeEditor canvas is an ImGui child window. After ed::End(), drawing
    // into its parent window's draw-list places boundary glyphs underneath that
    // child, regardless of submission order. Use the foreground list so side
    // icons are composited above nodes, links and the child canvas itself.
    ImDrawList* overlay = ImGui::GetForegroundDrawList();
    for (FramePin* pin : boundary) {
        if (pin->multiplexMember || !pin->externalGui ||
            !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain)) continue;
        const ImRect iconRect(position, position + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
        ImGui::SetCursorScreenPos(position);
        ImGui::PushID(pin->externalGui);
        ImGui::InvisibleButton("##boundaryIcon", ImVec2(24.f, 24.f));
        const bool boundaryHovered = ImGui::IsItemHovered();
        FramePin::drawExternalIcon(pin->externalGui, overlay, iconRect);
        ImGui::PopID();
        if (boundaryHovered) {
            view->draw_tool_tip(tooltipOwner, [pin]() {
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
    ImGui::SetCursorScreenPos(savedCursorScreen);
    ImGui::Dummy(ImVec2(0, 0));
}

void FrameNode::drawBoundaryAnchors(BaseNodeViewer* view, ImVec2 position, bool inputs) const {
    // canvas links require pins inside nodes. Transparent one-pixel
    // nodes bridge overlay boundary icons to the canvas link system.
    position += inputs ? ImVec2{21.f, 11.f} : ImVec2{5.f, 11.f};
    auto const& boundary = inputs ? boundaryInputsForDraw() : boundaryOutputsForDraw();
    ed::PinKind kind = inputs ? ed::PinKind::Output : ed::PinKind::Input;
    for (FramePin* pin : boundary) {
        if (pin->multiplexMember || !pin->externalGui ||
            !EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), pin->domain)) continue;
        auto nodeId = pin->externalGui->getAnchorNodeId();
        auto pinId = pin->externalGui->getInternalSocket()->getId();
        if (!view->registerNodeId(nodeId) || !view->registerPinId(pinId)) { position.y += 25.f; continue; }
        ed::PushStyleVar(ed::StyleVar_NodePadding, {0, 0, 0, 0});
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 0.f);
        ed::SetNodePosition(nodeId, ed::ScreenToCanvas(position));
        ed::BeginNode(nodeId);
        ed::BeginPin(pinId, kind);
        ImGui::Dummy({1, 1});
        ed::EndPin(); ed::EndNode();
        ImGui::PopStyleVar(); ed::PopStyleVar();
        position.y += 25.f;
    }
}

FrameNode& FrameNode::addChild(FrameNodeLayout childLayout, BaseNodeGui* childGui,
                               NodeActionGui* childAction) {
    // Plugin-created children are still transient presentation records, but a
    // persistent BaseNodeGui must configure them through exactly the same
    // buildFrame() contract as model-backed nodes.  The parent is only allowed
    // to override the presentation role (TreeBranch, ChildCanvas, ...).
    //
    // This is important for SOFA: constructing a partial FrameNode here used to
    // bypass callbacks/options installed by SofaNodeRefGui::buildFrame(), making
    // a SOFA child behave differently from an Assist child once it reached the
    // otherwise common FrameNode renderer.
    auto child = std::make_unique<FrameNode>();
    child->graph = graph;
    child->gui = childGui;
    child->parent = this;
    child->domain = GraphDomain::Data | GraphDomain::Task;

    if (childGui) {
        // First materialize the complete GUI-owned behavior.  buildFrame() may
        // recursively add presentation children and pins; FrameNode::addPin()
        // already routes those pins through the graph-wide records/indexes.
        childGui->buildFrame(*child);

        // A presentation parent may project the same persistent GUI in a layout
        // different from its intrinsic/default one.  Apply that role only after
        // buildFrame(), otherwise SofaNodeRefGui's default ChildCanvas layout
        // would overwrite TreeBranch (or vice versa).
        child->layout = childLayout;
        child->contextCanvas = childLayout == FrameNodeLayout::ChildCanvas;
        child->frameId = childGui->getId();

        // Keep the persistent ExpandableNodeGui as the single source of truth
        // for expansion state.  buildFrame() is free to provide a specialized
        // callback; only fill the generic callback when it did not provide one.
        if (auto* expandable = dynamic_cast<ExpandableNodeGui*>(childGui)) {
            child->expandable = true;
            child->expanded = child->forceChildren || expandable->isExpanded();
            if (!child->setExpanded) {
                child->setExpanded = [expandable](bool expanded) {
                    if (expandable->isExpanded() == expanded) return;
                    if (expanded) expandable->expand();
                    else expandable->shrink();
                };
            }
        }

        // Pin ordering is resolved once after the full presentation tree has
        // been constructed. Sorting here would be repeated by finalizeTree().
        child->configured = true;
    } else {
        // Non-GUI presentation helpers are allowed, but they have no behavior to
        // materialize.  They still obey the parent's presentation role.
        child->layout = childLayout;
        child->contextCanvas = childLayout == FrameNodeLayout::ChildCanvas;
        child->actionGui = childAction;
        child->configured = true;
    }

    // Explicit presentation actions (for example the SOFA attached placeholder)
    // override the visual GUI action target, but not the GUI-owned render state.
    child->actionGui = childAction ? childAction : childGui;

    FrameNode* result = child.get();
    ownedChildren.push_back(std::move(child));
    children.push_back(result);
    // SOFA nodes created through this presentation-only path never enter
    // EditorFrameGraph::addNode(), so the GUI index must be updated here.
    // Without it the navigation tree cannot resolve any SOFA child row.
    if (graph && childGui) graph->m_nodeGuiIndex.emplace(childGui, result);
    return *result;
}

FramePin* FrameNode::addPin(core::InternalDataOwner* owner, bool direct, bool header) {
    if (graph) {
        FramePin* result = graph->addPin(owner, this, classifyPin(owner), direct);
        if (result && header) {
            // Header/interface pins are still owned by the node that renders
            // them. They are intentionally excluded from directPins, but
            // focused-graph filtering and presentation links need that owner.
            if (!result->ownerNode) result->ownerNode = this;
            if (std::find(headerPins.begin(), headerPins.end(), result) == headerPins.end())
                headerPins.push_back(result);
            interfacePin = result;
        }
        return result;
    }
    return nullptr;
}

void FrameNode::finalizePins() {
    // A task output belongs only in the owning task's child output column.
    // Some GUI subclasses can expose the same connectable as a direct pin.
    // Keep the record in pins for links and task children, but never draw
    // its label a second time in the data/output section.
    std::unordered_set<core::BaseLocalTask*> displayedTasks;
    for (FramePin* pin : directPins) {
        if (!pin || !pin->gui || pin->gui->getPinType() != NodePinGui::PIN_TASK)
            continue;
        if (auto* task = dynamic_cast<core::BaseLocalTask*>(pin->model))
            displayedTasks.insert(task);
    }
    directPins.erase(std::remove_if(directPins.begin(), directPins.end(),
        [&displayedTasks](const FramePin* pin) {
            auto* signal = pin ? dynamic_cast<core::BaseSignalOut*>(pin->model) : nullptr;
            return signal && displayedTasks.count(signal->getOwner()) != 0;
        }), directPins.end());

    inoutPins.clear(); inputPins.clear(); outputPins.clear(); taskPins.clear();
    for (FramePin* pin : directPins) {
        if (!pin || !pin->gui) continue;
        switch (pin->gui->getPinType()) {
        case NodePinGui::PIN_INOUT: inoutPins.push_back(pin); break;
        case NodePinGui::PIN_INPUT: inputPins.push_back(pin); break;
        case NodePinGui::PIN_OUTPUT: outputPins.push_back(pin); break;
        case NodePinGui::PIN_TASK: taskPins.push_back(pin); break;
        }
    }
    // Keep semantic sections stable. InOut rows retain their canonical order,
    // while one-sided data/task/export rows use the previous rendered geometry
    // as slots so connected rows can move toward their visible remote endpoint
    // without forcing all unconnected rows below them.
    // The DataNode's own value row is the canonical first InOut row. Other
    // InOut values retain deterministic alphabetical ordering underneath it.
    std::stable_sort(inoutPins.begin(), inoutPins.end(), [](FramePin* a, FramePin* b) {
        const bool av = a && dynamic_cast<DataNodePin*>(a->gui);
        const bool bv = b && dynamic_cast<DataNodePin*>(b->gui);
        if (av != bv) return av;
        return pinLabelLess(a, b);
    });
    sortPinsByConnections(inputPins, graph);
    sortPinsByConnections(outputPins, graph);
    sortPinsByConnections(taskPins, graph);
    sortPinsByConnections(headerPins, graph);

    // Context boundary rows represent exported proxies. Unlike pins owned by
    // ordinary nodes (including TaskNodes), their ordering must not chase the
    // camera-dependent set of currently rendered cable endpoints every frame.
    // The graph retains the last proxy order and refreshes it only after node
    // positions/topology change.
    if (graph) graph->finalizeContextProxyPins(*this);

    // Tree/SOFA rendering feeds `directPins` to FramePin::drawList(), which
    // creates its own directional buckets.  If only the classified vectors
    // above are sorted, the tree path silently keeps the original collection
    // order.  Mirror each bucket's final rank back into directPins so ordinary
    // nodes and presentation-only SOFA rows use exactly the same ordering.
    std::unordered_map<FramePin*, std::size_t> rank;
    auto recordRanks = [&rank](const std::vector<FramePin*>& bucket) {
        for (std::size_t i = 0; i < bucket.size(); ++i) rank[bucket[i]] = i;
    };
    recordRanks(inoutPins);
    recordRanks(inputPins);
    recordRanks(outputPins);
    recordRanks(taskPins);
    std::stable_sort(directPins.begin(), directPins.end(), [&rank](FramePin* a, FramePin* b) {
        if (a == b) return false;
        if (!a || !a->gui) return b && b->gui;
        if (!b || !b->gui) return false;
        const auto ta = a->gui->getPinType();
        const auto tb = b->gui->getPinType();
        if (ta != tb) return static_cast<int>(ta) < static_cast<int>(tb);
        const auto ia = rank.find(a), ib = rank.find(b);
        if (ia != rank.end() && ib != rank.end() && ia->second != ib->second)
            return ia->second < ib->second;
        return pinLabelLess(a, b);
    });
}

void EditorFrameGraph::detectNodePositionChanges() {
    const auto projection = static_cast<std::size_t>(NodeEditor::getActiveProjection());
    auto& previousPositions = m_previousNodePositions[projection];
    std::unordered_set<BaseNodeGui*> liveGuis;
    std::unordered_set<FrameNode*> visitedFrames;
    bool changed = false;

    std::function<void(FrameNode*)> visit = [&](FrameNode* frame) {
        if (!frame || !visitedFrames.insert(frame).second) return;
        if (BaseNodeGui* gui = frame->gui) {
            liveGuis.insert(gui);
            const Vec2d position = gui->p_position.getValue();
            auto previous = previousPositions.find(gui);
            if (previous == previousPositions.end()
                || previous->second.guiLifetime.expired()
                || std::abs(previous->second.position[0] - position[0]) > 1e-6
                || std::abs(previous->second.position[1] - position[1]) > 1e-6) {
                changed = true;
            }
            previousPositions[gui] = {position, gui->popupLifetime()};
        }
        for (FrameNode* child : frame->children) visit(child);
    };

    if (m_contextNode) visit(m_contextNode);
    for (FrameNode* root : m_roots) visit(root);
    for (FrameNode& node : m_nodeStorage) visit(&node);

    // The map stores only pointer identities and weak lifetime tokens. Remove
    // expired/non-present entries without dereferencing old GUI pointers.
    for (auto it = previousPositions.begin(); it != previousPositions.end();) {
        if (!liveGuis.count(it->first) || it->second.guiLifetime.expired())
            it = previousPositions.erase(it);
        else
            ++it;
    }

    if (changed) ++m_nodePositionRevision[projection];
}

void EditorFrameGraph::finalizeContextProxyPins(FrameNode& node) {
    if (!node.gui) return;

    const auto projection = static_cast<std::size_t>(NodeEditor::getActiveProjection());
    auto& cached = m_contextProxyOrders[projection][node.gui];
    if (cached.guiLifetime.expired()) {
        cached = ContextProxyOrder{};
        cached.guiLifetime = node.gui->popupLifetime();
    }

    const auto geometryRevision = m_nodePositionRevision[projection];
    const bool geometryReady =
        m_nodePositionGeometryRevision[projection] == geometryRevision;
    bool topologyChanged = false;
    auto finalize = [&](std::vector<FramePin*>& pins, std::vector<const void*>& savedOrder) {
        auto identity = [](const FramePin* pin) -> const void* {
            if (!pin) return nullptr;
            return pin->model ? static_cast<const void*>(pin->model)
                              : static_cast<const void*>(pin->gui);
        };

        std::vector<const void*> currentOrder;
        currentOrder.reserve(pins.size());
        for (const FramePin* pin : pins)
            currentOrder.push_back(identity(pin));

        bool sameTopology = currentOrder.size() == savedOrder.size();
        if (sameTopology) {
            for (const void* current : currentOrder) {
                if (std::find(savedOrder.begin(), savedOrder.end(), current) == savedOrder.end()) {
                    sameTopology = false;
                    break;
                }
            }
        }

        if (!sameTopology) topologyChanged = true;
        const bool shouldReorder = geometryReady
            && (cached.geometryRevision != m_nodePositionRevision[projection] || !sameTopology);
        if (shouldReorder) {
            // This is the same crossing-minimizing ordering used for node-owned
            // pins, but it runs only on a stable geometry revision, not on each
            // camera pan/zoom frame.
            sortPinsByConnections(pins, this);
            savedOrder.clear();
            savedOrder.reserve(pins.size());
            for (const FramePin* pin : pins)
                savedOrder.push_back(identity(pin));
            return;
        }

        // Rebuild the transient FramePin records in the previous persistent
        // proxy order. Newly added rows are appended in their model declaration
        // order until their geometry has been rendered and can be ranked.
        if (!savedOrder.empty()) {
            std::unordered_map<const void*, FramePin*> byIdentity;
            byIdentity.reserve(pins.size());
            for (FramePin* pin : pins)
                if (pin) byIdentity.emplace(identity(pin), pin);

            std::vector<FramePin*> ordered;
            ordered.reserve(pins.size());
            std::unordered_set<const void*> placed;
            for (const void* key : savedOrder) {
                auto found = byIdentity.find(key);
                if (found == byIdentity.end() || !placed.insert(key).second) continue;
                ordered.push_back(found->second);
            }
            for (FramePin* pin : pins) {
                const void* key = identity(pin);
                if (placed.insert(key).second)
                    ordered.push_back(pin);
            }
            pins.swap(ordered);
        }

        // Bootstrap an order without claiming that it has been optimized for
        // the current geometry. captureRenderedPinGeometry() marks the revision
        // ready, and the next build then performs the one-time connection sort.
        if (savedOrder.empty() && !currentOrder.empty()) {
            savedOrder = std::move(currentOrder);
        }
    };

    finalize(node.contextInputs, cached.inputs);
    finalize(node.contextOutputs, cached.outputs);
    // A geometry revision is consumed only after this frame's complete pin
    // geometry has been captured. This prevents repeated re-sorts while the
    // camera moves and avoids sorting a newly changed topology against the
    // preceding frame's incomplete pin-position snapshot.
    if (geometryReady)
        // A changed proxy topology may introduce pins for which no rendered
        // geometry exists yet. Keep the cache pending for one complete render
        // pass, then rank the complete set on the next graph build.
        cached.geometryRevision = topologyChanged ? 0 : geometryRevision;
}

std::vector<FramePin*> FrameNode::resolvedSignalPins() const {
    // Internal signal rows and their synthetic pins are only rendered in
    // TaskFlow. Mixed/DataFlow previously scanned every descendant SOFA owner
    // multiple times to produce a list which was never displayed.
    if (NodeEditor::getActiveProjection() != GraphProjection::TaskFlow)
        return {};
    std::vector<FramePin*> result;
    std::unordered_set<FramePin*> seen;
    auto add = [&](FramePin* pin) {
        if (!pin || !pin->model || !isInternalDataSignalSource(pin->model)) return;
        if (!showAllInternalSignals() && !ownerHasVisibleInternalSignal(pin->model)) return;
        if (seen.insert(pin).second) result.push_back(pin);
    };

    for (FramePin* pin : directPins) add(pin);
    // Descendant source pins are retained for link discovery but are not
    // synthesized as visible internal signals in a preview or folded graph.
    if (forceChildren || showContainerInternalLinks(
            layout, expanded && childrenVisible(NodeEditor::getActiveProjection())))
        for (FramePin* pin : signalSourcePins) add(pin);
    return result;
}

const std::vector<FramePin*>& FrameNode::boundaryInputsForDraw() const {
    // SofaRoot computes a single visual owner for each public proxy. Once
    // that filtered view exists it is authoritative in every presentation:
    // falling back to contextInputs in TreeView redraws the same PinId on the
    // root after it has already been promoted to a visible descendant.
    if (filterSofaGraphBoundary)
        return sofaGraphInputProxies;
    if (containerDrawingMode(layout) == ContainerDrawingMode::Preview &&
        expanded && childrenVisible(NodeEditor::getActiveProjection()) &&
        hasHiddenSofaExports())
        return hiddenSofaInputProxies;
    return contextInputs;
}

const std::vector<FramePin*>& FrameNode::boundaryOutputsForDraw() const {
    if (filterSofaGraphBoundary)
        return sofaGraphOutputProxies;
    if (containerDrawingMode(layout) == ContainerDrawingMode::Preview &&
        expanded && childrenVisible(NodeEditor::getActiveProjection()) &&
        hasHiddenSofaExports())
        return hiddenSofaOutputProxies;
    return contextOutputs;
}

bool FrameNode::childrenVisible(GraphProjection projection) const {
    if (projection == GraphProjection::TaskFlow && !taskProjectionShowsChildren)
        return false;
    if (!expandable)
        return true;
    // A folded container is folded in every projection. TaskFlow must not
    // expose its children behind a proxy-only public boundary.
    return expanded;
}

double FrameNode::measureTreeContentWidth(double indent) const {
    // Preflight pass for SOFA trees. It estimates intrinsic row widths without
    // submitting nodes, then includes hierarchy indentation in one shared
    // column width. This prevents size feedback from Node Editor padding.
    double measured = std::max(ImGui::CalcTextSize(title.c_str()).x,
                               headerShowsSubtitle(*this) ? ImGui::CalcTextSize(subtitle.c_str()).x : 0.0f)
                      + HEADER_HORIZONTAL_BREATHING_ROOM;
    const double disclosureWidth = ImGui::GetFrameHeight() + ImGui::GetStyle().ItemSpacing.x;
    if (widget && widgetGraphPresentation(*this))
        measured += disclosureWidth;
    if (expandable) measured += disclosureWidth;
    if (interfacePin && isVisiblePin(interfacePin)) measured += PIN_ICON_SIZE;

    double inputWidth = 0, outputWidth = 0, otherWidth = 0;
    if (NodeEditor::getActiveProjection() == GraphProjection::TaskFlow) {
        std::unordered_set<core::SignalContainer*> measuredSignalContainers;
        for (const FramePin* pin : resolvedSignalPins()) {
            if (!pin || !pin->gui) continue;
            auto* container = signalContainerFor(pin->model);
            if (!container || !measuredSignalContainers.insert(container).second) continue;
            const char* ownerName = pin->gui->getName();
            for (auto* signal : container->getSignals()) {
                if (!signalVisibleInProjection(signal)) continue;
                std::string label;
                if (ownerName && *ownerName) {
                    label += ownerName;
                    label += ".";
                }
                label += signalRole(container, signal);
                otherWidth = std::max(otherWidth,
                    static_cast<double>(ImGui::CalcTextSize(label.c_str()).x + PIN_ICON_SIZE));
            }
        }
    }
    for (const FramePin* pin : directPins) {
        if (!pin || !pin->gui || !isVisiblePin(pin)) continue;
        const double labelTextWidth = ImGui::CalcTextSize(pin->label.c_str()).x;
        const double labelWidth = labelTextWidth + PIN_ICON_SIZE;
        switch (pin->gui->getPinType()) {
        case NodePinGui::PIN_INPUT: inputWidth = std::max(inputWidth, labelWidth); break;
        case NodePinGui::PIN_OUTPUT: outputWidth = std::max(outputWidth, labelWidth); break;
        case NodePinGui::PIN_INOUT: otherWidth = std::max(otherWidth, labelWidth + PIN_ICON_SIZE); break;
        case NodePinGui::PIN_TASK: {
            // Task rows are centred labels with their own input/output columns.
            // The compact node width must be known before SetNodeSize(), so
            // reproduce FramePin::draw(Task)'s intrinsic-width contract here.
            double taskInputWidth = 0.0, taskOutputWidth = 0.0;
            for (const FramePin* child : pin->taskInputs) {
                if (!isVisiblePin(child)) continue;
                taskInputWidth = std::max(taskInputWidth,
                    static_cast<double>(ImGui::CalcTextSize(child->label.c_str()).x + PIN_ICON_SIZE));
            }
            for (const FramePin* child : pin->taskOutputs) {
                if (!isVisiblePin(child)) continue;
                taskOutputWidth = std::max(taskOutputWidth,
                    static_cast<double>(ImGui::CalcTextSize(child->label.c_str()).x + PIN_ICON_SIZE));
            }
            if (NodeEditor::getActiveProjection() == GraphProjection::TaskFlow && pin->task) {
                for (auto* taskInput : pin->task->get_inputs()) {
                    if (!taskInput || dynamic_cast<core::TaskInput_BaseConnectable*>(taskInput)) continue;
                    taskInputWidth = std::max(taskInputWidth,
                        static_cast<double>(ImGui::CalcTextSize(taskInput->getName()).x + PIN_ICON_SIZE));
                }
                for (auto* requirement : pin->task->get_requirements()) {
                    if (!requirement) continue;
                    taskInputWidth = std::max(taskInputWidth,
                        static_cast<double>(ImGui::CalcTextSize("requirement").x + PIN_ICON_SIZE));
                }
            }
            const double taskWidth = std::max(labelTextWidth, taskInputWidth + taskOutputWidth) + 30.0;
            otherWidth = std::max(otherWidth, taskWidth);
            break;
        }
        }
    }
    // Match FramePin::drawList(): an empty directional section reserves no
    // space, while opposite pin columns keep the explicit 48-pixel gutter.
    const double directionalWidth = (inputWidth > 0.0 || outputWidth > 0.0)
        ? inputWidth + outputWidth + 48.0
        : 0.0;
    measured = std::max({measured, directionalWidth, otherWidth});

    // A folded preview measures only the public proxy rows. When expanded,
    // each child contributes its real pin widths through recursion below.
    if (showContainerProxyPins(layout, expanded && childrenVisible(NodeEditor::getActiveProjection()),
                                   hasHiddenSofaExports())) {
        double proxyInput = 0.0, proxyOutput = 0.0;
        for (const FramePin* pin : boundaryInputsForDraw())
            if (pin && !pin->multiplexMember && isVisiblePin(pin))
                proxyInput = std::max(proxyInput,
                    static_cast<double>(ImGui::CalcTextSize(pin->gui->getName()).x
                                        + PIN_ICON_SIZE * 1.5f));
        for (const FramePin* pin : boundaryOutputsForDraw())
            if (pin && !pin->multiplexMember && isVisiblePin(pin))
                proxyOutput = std::max(proxyOutput,
                    static_cast<double>(ImGui::CalcTextSize(pin->gui->getName()).x
                                        + PIN_ICON_SIZE * 1.5f));
        // A local pin and a proxy pin can share the same rendered row (for
        // example ConstraintJacobianAssembler.constraint_containers -> constraints).
        // Measuring proxies in isolation ignored that mixed pair, so their
        // labels could overlap even though direct/direct and proxy/proxy rows
        // had sufficient width.
        measured = std::max(measured,
                            std::max(inputWidth, proxyInput)
                            + std::max(outputWidth, proxyOutput) + 48.0);
    }

    // A leaf keeps the user-requested width as a minimum. p_size includes
    // Node Editor padding while this function measures content width.
    if (children.empty() && !expandable && gui && widget && widgetOpen())
        measured = std::max(measured,
                            std::max(1.0, gui->p_size.getValue()[0] - size_padding_x()));

    // Public sockets remain labelled even on a compact child. Account for
    // their labels before the editor fixes the node rectangle for this frame.
    double publicInput = 0.0, publicOutput = 0.0;
    for (BaseSocket* socket : externallyConnectedChildSockets(*this)) {
        if (!socket) continue;
        const double nameWidth = ImGui::CalcTextSize(socket->getName()).x;
        if (socket->type() == OUTPUT) publicOutput = std::max(publicOutput, nameWidth);
        else publicInput = std::max(publicInput, nameWidth);
    }
    if (publicInput > 0.0 || publicOutput > 0.0)
        measured = std::max(measured, publicInput + publicOutput
                           + 2.0 * PIN_ICON_SIZE + 24.0);
    measured += indent;
    // The returned width already includes this level's indentation.
    // Passing the accumulated indentation to descendants counted ancestor
    // offsets repeatedly (15 + 30 + 45 ...) instead of once per edge,
    // making the tree selection/decoration rectangle wider than its nodes.
    // Each recursive edge contributes exactly one indentation step.
    if (childrenVisible(NodeEditor::getActiveProjection()))
        for (const FrameNode* child : children)
            if (child && !child->detached)
                measured = std::max(measured, child->measureTreeContentWidth(15.0));
    return stablePixel(std::max(80.0, measured));
}

double FrameNode::measureCompactContentHeight() const {
    const double spacing = ImGui::GetStyle().ItemSpacing.y;

    // Mirror drawHeader(), including the spacing generated by its real ImGui
    // items. The old estimate used only glyph/frame heights and therefore hid
    // several pixels of task-only nodes once EndNode stopped auto-growing them.
    double header = std::max<double>(ImGui::GetFrameHeight(), ImGui::GetTextLineHeight())
                    + spacing;
    if (headerShowsSubtitle(*this) && !subtitle.empty())
        header += ImGui::CalcTextSize(subtitle.c_str()).y + spacing;

    bool visibleHeaderPin = false;
    for (const FramePin* pin : headerPins)
        if (pin && pin != interfacePin && isVisiblePin(pin)) {
            visibleHeaderPin = true;
            break;
        }
    if (interfacePin && isVisiblePin(interfacePin))
        visibleHeaderPin = true;

    if (visibleHeaderPin) {
        const double pinBottom = (widget || expandable ? 16.0 : 0.0) + PIN_ICON_SIZE;
        if (pinBottom > header)
            header = pinBottom + spacing; // zero Dummy used to commit headerPinBottom
    }
    header += HEADER_VERTICAL_BREATHING_ROOM + spacing; // final breathing Dummy

    std::vector<FramePin*> dataPins;
    dataPins.reserve(inoutPins.size() + inputPins.size() + outputPins.size());
    dataPins.insert(dataPins.end(), inoutPins.begin(), inoutPins.end());
    dataPins.insert(dataPins.end(), inputPins.begin(), inputPins.end());
    dataPins.insert(dataPins.end(), outputPins.begin(), outputPins.end());

    const auto signalPins = resolvedSignalPins();
    const bool hasSignals = internalSignalRowCount(signalPins) > 0;
    const bool hasBoundary = showContainerProxyPins(layout, expanded && childrenVisible(NodeEditor::getActiveProjection()),
                                   hasHiddenSofaExports())
                             && ((visibleBoundaryPinCount(boundaryInputsForDraw()) != 0) || (visibleBoundaryPinCount(boundaryOutputsForDraw()) != 0));
    const bool hasData = hasVisiblePins(dataPins) || hasBoundary || hasSignals;
    const bool hasTasks = hasVisiblePins(taskPins);

    double height = header;
    if (hasData || hasTasks)
        height += sectionSeparatorHeight();

    if (hasData)
        height += hasBoundary ? dataAndExportedPinsAdvance(*this)
                              : pinListAdvance(dataPins, &signalPins,
                                               layout == FrameNodeLayout::TreeRoot);

    if (hasData && hasTasks)
        height += sectionSeparatorHeight();

    if (hasTasks)
        height += pinListAdvance(taskPins);

    return stablePixel(std::max(
        40.0, height + size_padding_y() + NODE_BOTTOM_BREATHING_ROOM));
}


Vec2d FrameNode::measureFoldedChildSize() const {
    // A child out of hover occupies its minimum header rectangle, not its
    // former full data/task row height. Header controls remain interactive.
    const float spacing = ImGui::GetStyle().ItemSpacing.y;
    const float controlWidth = ImGui::GetFrameHeight() + spacing;
    const double textWidth = std::max(ImGui::CalcTextSize(title.c_str()).x,
                                      headerShowsSubtitle(*this) ? ImGui::CalcTextSize(subtitle.c_str()).x : 0.0f);
    const double controls = (widget && widgetGraphPresentation(*this) ? controlWidth : 0.0)
                            + (expandable ? controlWidth : 0.0);
    const double width = std::max(80.0,
        textWidth + controls + HEADER_HORIZONTAL_BREATHING_ROOM + size_padding_x());
    if (compactTreeHeader(*this) && !showCompactSubtitle) {
        const double titleHeight = expandable ? ImGui::GetFrameHeight()
                                              : ImGui::GetTextLineHeight();
        return {stablePixel(width), stablePixel(titleHeight + spacing + 6.0)};
    }
    double header = std::max<double>(ImGui::GetFrameHeight(), ImGui::GetTextLineHeight())
                    + spacing;
    if (headerShowsSubtitle(*this) && !subtitle.empty()) header += ImGui::CalcTextSize(subtitle.c_str()).y + spacing;
    if (headerShowsSubtitle(*this) && (interfacePin || !headerPins.empty()))
        header = std::max(header,
            static_cast<double>((widget || expandable ? 16.0f : 0.0f)
                                + PIN_ICON_SIZE + spacing));
    header += HEADER_VERTICAL_BREATHING_ROOM + spacing;
    // Exported sockets use header anchors, not additional labelled rows.
    return {stablePixel(width),
            stablePixel(std::max(40.0, header + size_padding_y()
                                         + NODE_BOTTOM_BREATHING_ROOM))};
}

void FrameNode::drawCompactPinAnchors(BaseNodeViewer* view, ImVec2 origin,
                                       float width, float headerHeight) const {
    // Native PinIds are mandatory even when their rows disappear: retain every
    // connector at the compact header's left/right edges so connected links
    // never terminate at an off-node location or vanish with the row labels.
    if (!view) return;
    const ImVec2 savedCursor = ImGui::GetCursorPos();
    const ImVec2 clipPoint = ImGui::GetCursorScreenPos();
    const auto exported = externallyConnectedChildSockets(*this);
    ImGui::PushClipRect(clipPoint, clipPoint, true);
    // Compact pins still need native link pivots, but must not offer 24x24
    // hit targets at one identical point. Small distributed 1px anchors keep
    // links while minimizing accidental pin picks on the compact header.
    const float leftX = origin.x;
    const float rightX = origin.x + std::max(0.0f, width - 1.0f);
    unsigned inputSlot = 0, outputSlot = 0;
    auto pinAt = [&](ed::PinId id, ed::PinKind kind) {
        if (!id || !view->registerPinId(id)) return;
        const bool output = kind == ed::PinKind::Output;
        const unsigned slot = output ? outputSlot++ : inputSlot++;
        const float usableHeight = std::max(1.0f, headerHeight - 4.0f);
        const float y = origin.y + 2.0f
            + std::fmod(static_cast<float>(slot) * 3.0f, usableHeight);
        ImGui::SetCursorPos(ImVec2(output ? rightX : leftX, y));
        ed::BeginPin(id, kind);
        ImGui::Dummy(ImVec2(1.0f, 1.0f));
        ed::EndPin();
    };
    auto socketAt = [&](BaseSocket* socket) {
        if (!socket || !socketAcceptedInProjection(socket)) return;
        const bool forceSignal =
            NodeEditor::getActiveProjection() == GraphProjection::TaskFlow;
        if (!socket->isVisible() && !forceSignal) return;
        pinAt(socket->getId(), socket->type() == OUTPUT
                               ? ed::PinKind::Output : ed::PinKind::Input);
        socket->finishFrame();
    };

    std::function<void(const FramePin*)> submit = [&](const FramePin* pin) {
        if (!pin || !isVisiblePin(pin)) return;
        {
            if (pin->externalGui) {
                BaseExternalNodePin* ext = pin->externalGui;
                if (auto* inside = ext->getInternalSocket())
                    pinAt(inside->getId(), ext->internal_PinSide());
                if (auto* outside = ext->getExternalSocket())
                    pinAt(outside->getId(), ext->external_PinSide());
            } else {
                socketAt(pin->inputSocket);
                socketAt(pin->outputSocket);
            }
        }
        for (FramePin* input : pin->taskInputs) submit(input);
        for (FramePin* output : pin->taskOutputs) submit(output);
        if (pin->task && NodeEditor::getActiveProjection() == GraphProjection::TaskFlow) {
            for (auto* input : pin->task->get_inputs())
                if (input && !dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                    pinAt(ed::PinId(input), ed::PinKind::Input);
            for (auto* requirement : pin->task->get_requirements())
                if (requirement) pinAt(ed::PinId(requirement), ed::PinKind::Input);
        }
    };
    for (FramePin* pin : directPins) submit(pin);
    for (FramePin* pin : headerPins) submit(pin);
    if (interfacePin) submit(interfacePin);
    for (FramePin* pin : boundaryInputsForDraw()) submit(pin);
    for (FramePin* pin : boundaryOutputsForDraw()) submit(pin);

    if (NodeEditor::getActiveProjection() == GraphProjection::TaskFlow) {
        std::unordered_set<core::SignalContainer*> seen;
        for (FramePin* pin : resolvedSignalPins()) {
            if (!pin || !pin->model || !isInternalDataSignalSource(pin->model)) continue;
            auto* container = signalContainerFor(pin->model);
            if (!container || !seen.insert(container).second) continue;
            for (auto* signal : container->getSignals())
                if (signalVisibleInProjection(signal))
                    pinAt(ed::PinId(signal), ed::PinKind::Output);
        }
    }
    // Exports keep their real native IDs even when the ordinary row is hidden.
    for (BaseSocket* socket : exported) {
        pinAt(socket->getId(), socket->type() == OUTPUT ? ed::PinKind::Output : ed::PinKind::Input);
        socket->finishFrame();
    }
    ImGui::PopClipRect();
    ImGui::SetCursorPos(savedCursor);
}

Vec2d FrameNode::drawTreeItem(BaseNodeViewer* view, double x, double y,
                              double width, double indent, bool standalone) const {
    // Tree drawing is deterministic: the parent supplies a shared column,
    // children consume indentation from that column, and rows are stacked
    // vertically from measured Node Editor heights.
    if (!gui || !gui->p_visible.getValue()) return {};
    if (floatingGroupDrag) {
        // Preserve the original tree slot, but do not render a second copy:
        // NodeView submits this FrameNode as a floating component afterwards.
        return {std::max(1.0, width - indent),
                std::max(1.0, measureCompactContentHeight())};
    }
    if (layout == FrameNodeLayout::TreeBranch && detached && !standalone) {
        // A detached branch is represented twice conceptually but never with
        // the same ID: a placeholder remains in the tree and the real node is
        // drawn later at its saved standalone position.
        if (!view->registerNodeId(placeholderId)) return {};
        const Vec4f color = groupDropColor(view, gui,
            resolveColor ? resolveColor(view) : Vec4f(0.3f, 0.3f, 0.3f, 1.f));
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(color[0], color[1], color[2], color[3]));
        // Detached placeholders occupy the original child's indented tree
        // column, not the root column. Match ordinary attached branches.
        ed::SetNodePosition(placeholderId, ImVec2(x + indent, y));
        // The inline painter needs the rectangle before BeginNode. Otherwise
        // EndNode draws this SOFA placeholder in the global background layer,
        // behind unrelated nodes regardless of its selected Z.
        const float placeholderHeight = static_cast<float>(std::max(
            40.0, static_cast<double>(ImGui::GetFrameHeight()
                 + ImGui::GetTextLineHeightWithSpacing()
                 + size_padding_y() + HEADER_VERTICAL_BREATHING_ROOM)));
        ed::SetNodeSize(placeholderId, ImVec2(
            static_cast<float>(std::max(1.0, width - indent + size_padding_x())),
            placeholderHeight));
        ed::BeginNode(placeholderId);
        safeDummy(ImVec2(static_cast<float>(width - indent), 0.0f));
        drawHeader(view, static_cast<float>(width - indent),
                   nullptr, nullptr, nullptr, "[DETACHED]", false, false);
        ed::EndNode();
        ed::PopStyleColor();
        return {width - indent, ed::GetNodeSize(placeholderId).y};
    }

    const ed::NodeId id = frameId ? frameId : (gui ? gui->getId() : ed::NodeId::Invalid);
    if (!id || !view->registerNodeId(id)) return {};
    // A model child keeps its persistent layout preference while it is
    // projected into a tree. Its structural role must therefore come from the
    // resolved hierarchy, not from that preference.
    // Pruned descendants do not turn a collapsed SOFA branch into a leaf.
    const bool leaf = children.empty() && !childrenPruned;
    Vec2d* editableSize = leaf && gui && allowTreeResize
        ? &gui->p_size.beginEdit() : nullptr;
    const Vec4f color = groupDropColor(view, gui,
            resolveColor ? resolveColor(view) : Vec4f(0.3f, 0.3f, 0.3f, 1.f));
    // `width` is the common tree column. Indentation consumes space on the
    // left, so every attached item keeps the same right edge.
    const double contentWidth = std::max(1.0, width - indent);
    if (editableSize && widgetOpen())
        (*editableSize)[1] = std::max((*editableSize)[1], 180.0);
    const bool compactChild = !standalone && parent
                              && !childPinVisualsVisible(*this)
                              && !widgetOpen();
    ScopedCompactNodePadding compactPadding(compactChild && compactTreeHeader(*this));
    const double requestedHeight = compactChild ? 0.0
                                 : (editableSize ? (*editableSize)[1] : 0.0);
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(color[0], color[1], color[2], color[3]));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, color[3]);

    ed::SetNodePosition(id, ImVec2(x + indent, y));
    // Tree rows previously provided their size only after submitting their
    // pins/content. That forced the canvas backend to draw the node body in
    // its global background channel, so an elevated SOFA node still appeared
    // behind ordinary nodes. Preflight the compact extent before BeginNode.
    // The final measured size below remains authoritative for geometry.
    const double initialHeight = std::max(requestedHeight,
        compactChild ? measureFoldedChildSize()[1] : measureCompactContentHeight());
    ed::SetNodeSize(id, ImVec2(
        static_cast<float>(contentWidth + size_padding_x()),
        static_cast<float>(std::max(1.0, initialHeight))));
    // A persistent node id may have been rendered as an expanded ChildCanvas
    // group on a previous frame. Group state is sticky in the backend; clear
    // it explicitly when the same object returns to a Tree preview so its
    // category/block NodeBg colour is restored.
    ed::SetNodeIsGroup(id, false);
    ed::BeginNode(id);
    const ImVec2 origin = ImGui::GetCursorPos();
    double resultWidth = std::max(contentWidth,
                                  static_cast<double>(drawHeader(view, static_cast<float>(contentWidth - (leaf ? 10 : 0)))));
    if (compactChild) {
        drawCompactPinAnchors(view, origin, static_cast<float>(contentWidth),
                              ImGui::GetCursorPosY() - origin.y);
    } else {
        // Expanded tree rows retain their complete pin layout.
        const auto signalPins = resolvedSignalPins();
        const bool hasSignals = internalSignalRowCount(signalPins) > 0;
        const bool hasBoundary = showContainerProxyPins(layout, expanded && childrenVisible(NodeEditor::getActiveProjection()),
                                       hasHiddenSofaExports())
                                 && ((visibleBoundaryPinCount(boundaryInputsForDraw()) != 0) || (visibleBoundaryPinCount(boundaryOutputsForDraw()) != 0));
        if (hasVisiblePins(directPins) || hasBoundary || hasSignals) drawSectionSeparator(contentWidth);
        resultWidth = std::max(resultWidth,
                               hasBoundary ? drawDataAndExportedPins(view, static_cast<float>(contentWidth))
                                           : FramePin::drawList(view, directPins, static_cast<float>(contentWidth), &signalPins));
        if (hasBoundary && hasVisiblePins(taskPins))
            resultWidth = std::max(resultWidth,
                                   FramePin::drawList(view, taskPins, static_cast<float>(contentWidth)));
        // The visible rows own their real anchors. In particular a promoted
        // proxy replaces its original socket: do not recreate an invisible
        // original in the header, where it could steal picking or routing.
    }
    if (widgetOpen()) {
        drawSectionSeparator(static_cast<float>(contentWidth));
        const float widgetY = ImGui::GetCursorPosY();
        // The post-node screen-space overlay is the sole widget renderer.
        // Never submit an inline widget inside transformed canvas coordinates.
        ImGui::SetCursorPosY(widgetY);
    }
    // Width must be constrained from the node-local origin. Pin rendering may
    // leave the cursor shifted to the right; using that cursor would add the
    // shift (and visually the tree indentation) to the node width.
    ImGui::SetCursorPosX(origin.x);
    const double usedHeight = ImGui::GetCursorPosY() - origin.y;
    ImGui::Dummy(ImVec2(contentWidth,
                        std::max(0.0, requestedHeight - usedHeight - size_padding_y())));
    // Tree/SOFA rows use a transient column width. Make the displayed box
    // explicit so ImGui content (notably previews/widgets) can never enlarge it
    // and then feed that enlargement back into the next tree measurement.
    // Hidden/exported pin anchors are confined to the header and never add
    // rows. Keep this extent independent of the number of exported sockets.
    const double displayHeight = std::max({
        requestedHeight,
        usedHeight + size_padding_y() + (compactChild ? 0.0 : NODE_BOTTOM_BREATHING_ROOM),
        compactChild ? measureFoldedChildSize()[1] : 0.0});
    ed::SetNodeSize(id, ImVec2(static_cast<float>(contentWidth + size_padding_x()),
                               static_cast<float>(std::max(1.0, displayHeight))));
    ed::EndNode();
    ImGui::PopStyleVar();
    ed::PopStyleColor();

    const ImVec2 actual = ed::GetNodePosition(id);
    const ImVec2 actualSize = ed::GetNodeSize(id);
    if (leaf && gui)
        gui->m_header_size[1] = stablePixel(usedHeight + size_padding_y());
    if (editableSize) {
        // p_size is a user/model minimum, not a measurement accumulator. SOFA
        // TreeLeaf nodes used to max() the measured row into p_size every frame;
        // a preview wider by even a few pixels therefore created an unbounded
        // measure -> persist -> wider column -> measure feedback loop. Bootstrap
        // only an uninitialised dimension, then leave it authoritative.
        if ((*editableSize)[0] <= 1.0)
            (*editableSize)[0] = stablePixel(resultWidth + size_padding_x());
        if ((*editableSize)[1] <= 1.0)
            (*editableSize)[1] = stablePixel(
                usedHeight + size_padding_y() + NODE_BOTTOM_BREATHING_ROOM);
    }
    if (leaf && allowTreeResize && widget && widgetOpen() && drawResize)
        drawResize(view);
    if (editableSize) gui->p_size.endEdit();
    const float nodeHeight = actualSize.y;
    // Node Editor may enlarge a node beyond our requested content width (long
    // labels, interface pins, padding). Propagate its measured right edge to
    // the root frame instead of relying on the pre-draw width estimate.
    // Hovering expands pin labels, but the TreeView column was already sized
    // by measureTreeContentWidth(). Do not let a transient label requirement
    // widen the containing block rectangle; retain only actual submitted node
    // geometry and the shared column extent.
    resultWidth = std::max(contentWidth,
                           geometry::relativeRightExtent(x, actual.x, actualSize.x));
    double bottom = y + nodeHeight;
    // Each child row chooses its own padding; do not inherit its parent's
    // collapsed-name style when a descendant has a permanent connection.
    compactPadding.restore();
    if (!leaf && expandable && childrenVisible(NodeEditor::getActiveProjection())) {
        std::vector<ImVec2> childAnchors;
        for (FrameNode* child : children) {
            if (!child || !child->gui || !child->gui->p_visible.getValue()) continue;
            // SOFA's scene tree is a contiguous stack: a SofaNode and its
            // component rows share one visual column without inter-node air.
            // Ordinary ASSIST trees retain their subtle separation.
            bottom += sofaPresentation ? 0.0 : TREE_NODE_GAP;
            Vec2d childSize = child->drawTreeItem(view, x, bottom, width, indent + 15);
            resultWidth = std::max(resultWidth, childSize[0]);
            const ed::NodeId childId =
                (child->detached && child->layout == FrameNodeLayout::TreeBranch)
                    ? child->placeholderId
                    : (child->frameId ? child->frameId : child->gui->getId());
            if (childId) {
                const ImVec2 childPosition = ed::GetNodePosition(childId);
                const ImVec2 childNodeSize = ed::GetNodeSize(childId);
                childAnchors.emplace_back(
                    childPosition.x,
                    childPosition.y + std::min(14.0f, childNodeSize.y * 0.5f));
            }
            bottom += childSize[1];
        }
        // Tree hierarchy cue shared by ordinary ASSIST blocks and SOFA:
        // children are inset by one step and connected to a subtle vertical
        // rail. Stop at the last direct child rather than extending through
        // the complete descendant subtree.
        if (!childAnchors.empty()) {
            const float railX = actual.x + 7.0f;
            const ImColor railColor(200, 200, 200, 150);
            const float thickness = 2.0f * ed::GetCurrentZoom();
            ImDrawList* drawList = ImGui::GetWindowDrawList();
            drawList->AddLine(
                ed::CanvasToScreen(ImVec2(railX, actual.y + nodeHeight)),
                ed::CanvasToScreen(ImVec2(railX, childAnchors.back().y)),
                railColor, thickness);
            for (const ImVec2& anchor : childAnchors)
                drawList->AddLine(ed::CanvasToScreen(ImVec2(railX, anchor.y)),
                                  ed::CanvasToScreen(anchor), railColor, thickness);
        }
    }
    const double height = bottom - y;
    if (!leaf && (ed::GetHoveredNode() == id || ed::IsNodeSelected(id) ||
                  pendingGroupingTarget(view, gui))) {
        const float subtreeRight = static_cast<float>(x + resultWidth);
        const ImColor outline = pendingGroupingTarget(view, gui)
            ? ImColor(255, 255, 225, 255)
            : ImColor(ed::GetStyle().Colors[ed::StyleColor_SelNodeBorder]);
        imgui_compat::addRect(
            ImGui::GetWindowDrawList(),
            ed::CanvasToScreen(actual - ImVec2(2.0f, 2.0f)),
            ed::CanvasToScreen(ImVec2(subtreeRight + 2.0f,
                                      static_cast<float>(bottom + 4.0))),
            outline, ed::GetStyle().NodeRounding * ed::GetCurrentZoom(),
            ImDrawFlags_RoundCornersAll, 3.0f * ed::GetCurrentZoom());
    }
    if (gui) {
        // Branch size is derived from the tree. Leaves keep their persistent
        // p_size so a manual resize can define the tree's minimum width/height.
        if (!leaf)
            gui->p_size.setValue({stablePixel(std::max(resultWidth, static_cast<double>(actualSize.x))),
                                  stablePixel(height)});
        gui->m_absolute_position = {actual.x, actual.y};
    }
    return {resultWidth, height};
}

void FrameNode::drawDetachedItems(BaseNodeViewer* view) const {
    // Second tree pass: placeholders have already reserved hierarchy space;
    // now draw each real detached branch at its persistent canvas position.
    if (layout == FrameNodeLayout::TreeBranch && detached && gui) {
        const Vec2d position = gui->p_position.getValue();
        drawTreeItem(view, position[0], position[1], measureTreeContentWidth(), 0, true);
    }
    for (FrameNode* child : children) child->drawDetachedItems(view);
}

void FrameNode::drawTreeRoot(BaseNodeViewer* view) const {
    // The root orchestrates the SOFA column. Width is calculated before any
    // node submission; the decoration rectangle is calculated afterwards from
    // actual right/bottom extents and never fed back into the layout width.
    if (!gui || !view->registerNodeId(gui->getId())) return;
    const Vec2d position = gui->p_position.getValue();
    // A collapsed SOFA branch intentionally has no materialized child records.
    // It is not a leaf: the proxy-only compact boundary must not reuse its
    // old fully expanded p_size as the header's minimum height.
    const bool leaf = children.empty() && !childrenPruned;
    const double contentWidth = measureTreeContentWidth();
    // An expandable TreeRoot stores the *total tree* size in p_size.
    // That cannot be used as the height of its own header box: doing so
    // grows its saved height by the sum of descendants every frame.
    // Root dimensions are editable only for an ordinary non-tree leaf.
    Vec2d* editableSize = (leaf && !expandable) ? &gui->p_size.beginEdit() : nullptr;
    const double width = contentWidth + size_padding_x();
    const double requestedHeight = editableSize ? (*editableSize)[1] : 0.0;
    const Vec4f color = groupDropColor(view, gui,
            resolveColor ? resolveColor(view) : Vec4f(0.3f, 0.3f, 0.3f, 1.f));
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(color[0], color[1], color[2], color[3]));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, color[3]);

    ed::SetNodePosition(gui->getId(), {static_cast<float>(position[0]), static_cast<float>(position[1])});
    // Match ordinary ASSIST nodes: submit the root rectangle in the same
    // painter-order channel as its labels and pins. Its persisted p_size can
    // contain the whole SOFA tree, so use only the compact header/pin height
    // here; full tree geometry is measured separately below.
    const double initialRootHeight = std::max(requestedHeight, measureCompactContentHeight());
    ed::SetNodeSize(gui->getId(), ImVec2(
        static_cast<float>(std::max(1.0, width)),
        static_cast<float>(std::max(1.0, initialRootHeight))));
    // See drawTreeItem(): switching Graph -> Tree must not retain GroupBg.
    ed::SetNodeIsGroup(gui->getId(), false);
    ed::BeginNode(gui->getId());
    const ImVec2 origin = ImGui::GetCursorPos();
    gui->m_header_size[0] = drawHeader(view, static_cast<float>(contentWidth))
                            + size_padding_x();
    // Public proxy rows are the only folded-preview boundary.
    const auto signalPins = resolvedSignalPins();
    const bool hasSignals = internalSignalRowCount(signalPins) > 0;
    const bool hasBoundary = showContainerProxyPins(layout, expanded && childrenVisible(NodeEditor::getActiveProjection()),
                                   hasHiddenSofaExports())
                             && ((visibleBoundaryPinCount(boundaryInputsForDraw()) != 0) || (visibleBoundaryPinCount(boundaryOutputsForDraw()) != 0));
    if (hasVisiblePins(directPins) || hasBoundary || hasSignals)
        drawSectionSeparator(static_cast<float>(contentWidth));
    double requiredWidth = hasBoundary
                               ? drawDataAndExportedPins(view, static_cast<float>(contentWidth))
                               : FramePin::drawList(view, directPins, static_cast<float>(contentWidth), &signalPins, true);
    if (hasBoundary && hasVisiblePins(taskPins))
        requiredWidth = std::max(requiredWidth, FramePin::drawList(view, taskPins, static_cast<float>(contentWidth)));
    gui->m_header_size[0] = std::max(gui->m_header_size[0],
                                     requiredWidth + size_padding_x());
    gui->m_header_size[1] = ImGui::GetCursorPosY() - origin.y;
    ImGui::SetCursorPosX(origin.x);
    safeDummy(ImVec2(static_cast<float>(width - size_padding_x()),
                     static_cast<float>(std::max(0.0, requestedHeight - gui->m_header_size[1] - size_padding_y()))));
    const double rootDisplayHeight = std::max(
        requestedHeight,
        gui->m_header_size[1] + size_padding_y() + NODE_BOTTOM_BREATHING_ROOM);
    ed::SetNodeSize(gui->getId(), ImVec2(static_cast<float>(std::max(1.0, width)),
                                         static_cast<float>(std::max(1.0, rootDisplayHeight))));
    ed::EndNode();
    ImGui::PopStyleVar();
    ed::PopStyleColor();

    const ImVec2 rootSize = ed::GetNodeSize(gui->getId());
    if (leaf)
        gui->m_header_size[1] = stablePixel(gui->m_header_size[1] + size_padding_y());
    if (leaf && widget && widgetOpen() && drawResize) drawResize(view);
    if (editableSize) gui->p_size.endEdit();
    double rectangleWidth = std::max<double>(contentWidth, rootSize.x);
    // The backend's root size includes its own accumulated node padding after
    // the long SOFA proxy table. That interaction extent is larger than the
    // coloured rectangle actually drawn and used to leave a conspicuous blank
    // strip before the first child. Stack the tree from the authoritative
    // visual height computed above.
    const double rootVisualHeight = rootDisplayHeight;
    double bottom = position[1] + rootVisualHeight;
    if (expandable && !children.empty() &&
        childrenVisible(NodeEditor::getActiveProjection())) {
        std::vector<ImVec2> childAnchors;
        for (FrameNode* child : children) {
            if (!child || !child->gui || !child->gui->p_visible.getValue()) continue;
            bottom += sofaPresentation ? 0.0 : TREE_NODE_GAP;
            Vec2d size = child->drawTreeItem(view, position[0], bottom,
                                             contentWidth, 15.0);
            rectangleWidth = std::max(rectangleWidth, size[0]);
            const ed::NodeId childId =
                (child->detached && child->layout == FrameNodeLayout::TreeBranch)
                    ? child->placeholderId
                    : (child->frameId ? child->frameId : child->gui->getId());
            if (childId) {
                const ImVec2 childPosition = ed::GetNodePosition(childId);
                const ImVec2 childSize = ed::GetNodeSize(childId);
                childAnchors.emplace_back(
                    childPosition.x,
                    childPosition.y + std::min(14.0f, childSize.y * 0.5f));
            }
            bottom += size[1];
        }

        if (!childAnchors.empty()) {
            const float railX = static_cast<float>(position[0] + 7.0);
            const ImColor railColor(200, 200, 200, 150);
            const float thickness = 2.0f * ed::GetCurrentZoom();
            ImDrawList* drawList = ImGui::GetWindowDrawList();
            drawList->AddLine(
                ed::CanvasToScreen(ImVec2(railX,
                    static_cast<float>(position[1] + rootVisualHeight))),
                ed::CanvasToScreen(ImVec2(railX, childAnchors.back().y)),
                railColor, thickness);
            for (const ImVec2& anchor : childAnchors)
                drawList->AddLine(ed::CanvasToScreen(ImVec2(railX, anchor.y)),
                                  ed::CanvasToScreen(anchor), railColor, thickness);
        }

        // Keep the tree's visual stacking semantic rather than geometric:
        // every attached child is one layer above its parent. This mirrors the
        // already-working ChildCanvas policy (parent z, child z+1) and avoids the
        // old y-based Z arbitration that made tree interaction unstable.
        // Apply it after node submission so newly-created editor nodes are also
        // present when their Z value is assigned.
        const float rootZ = ed::GetNodeZPosition(gui->getId());
        std::function<void(const FrameNode*, float)> raiseAttachedChildren;
        raiseAttachedChildren = [&](const FrameNode* parentNode, float parentZ) {
            if (!parentNode) return;
            for (const FrameNode* child : parentNode->children) {
                if (!child || !child->gui) continue;

                ed::NodeId visibleId = ed::NodeId::Invalid;
                if (child->detached && child->layout == FrameNodeLayout::TreeBranch)
                    visibleId = child->placeholderId;
                else
                    visibleId = child->frameId ? child->frameId : child->gui->getId();

                if (visibleId && ed::GetNodeZPosition(visibleId) <= parentZ)
                    ed::SetNodeZPosition(visibleId, parentZ + 1.0f);

                // Apply the same projection-dependent child visibility as
                // drawTreeItem(); a folded context never submits descendants.
                if (!child->detached && child->childrenVisible(NodeEditor::getActiveProjection()))
                    raiseAttachedChildren(child, parentZ + 1.0f);
            }
        };
        raiseAttachedChildren(this, rootZ);

        const ImVec2 actual = ed::GetNodePosition(gui->getId());
        const float treeHeight = bottom - position[1];
        const bool highlighted = ed::GetHoveredNode() == gui->getId() ||
                                 ed::IsNodeSelected(gui->getId()) ||
                                 pendingGroupingTarget(view, gui);
        const ImVec2 outlineMin = highlighted
            ? ImVec2(actual.x - 2.0f, actual.y - 2.0f)
            : ImVec2(actual.x, actual.y + static_cast<float>(rootVisualHeight));
        const ImColor outlineColor = pendingGroupingTarget(view, gui)
            ? ImColor(255, 255, 225, 255)
            : (highlighted
                ? ImColor(ed::GetStyle().Colors[ed::StyleColor_SelNodeBorder])
                : ImColor(200, 200, 200, 200));
        imgui_compat::addRect(
            ImGui::GetWindowDrawList(),
            ed::CanvasToScreen(outlineMin),
            ed::CanvasToScreen(ImVec2(actual.x + rectangleWidth + (highlighted ? 2.0f : 0.0f),
                                      actual.y + treeHeight + (highlighted ? 4.0f : 2.0f))),
            outlineColor,
            ed::GetStyle().NodeRounding * ed::GetCurrentZoom(),
            ImDrawFlags_RoundCornersAll, 3.0f * ed::GetCurrentZoom());
        gui->p_size.setValue({stablePixel(std::max(width, rectangleWidth)),
                              stablePixel(bottom - position[1] + size_padding_y())});
    } else if (expandable || !children.empty() || childrenPruned) {
        // Empty/closed roots must not retain their former full-tree extent.
        // The compact header alone determines this presentation size.
        // An ImGui header can finish taller than the estimated header height.
        // Persist at least the rectangle actually submitted for this collapsed
        // root, rather than letting the geometry validator encounter a shorter
        // stored height on the very same frame.
        gui->p_size.setValue({stablePixel(std::max({width, static_cast<double>(rootSize.x),
                                                   gui->m_header_size[0] + size_padding_x()})),
                              stablePixel(std::max(static_cast<double>(rootSize.y),
                                                   gui->m_header_size[1] + size_padding_y()))});
    }
    drawDetachedItems(view);
    const ImVec2 absolute = ed::GetNodePosition(gui->getId());
    gui->m_absolute_position = {absolute.x, absolute.y};
}

void FrameNode::draw(BaseNodeViewer* view) const {
    // Single canvas rendering entry point. Layout selects behavior as data;
    // there are intentionally no specialized FrameNode renderer subclasses.
    if (!gui || !gui->p_visible.getValue()) return;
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
        if (!view->registerNodeId(state->getId())) return;
        if (beginDraw) beginDraw();
        const bool groupingTarget = pendingGroupingTarget(view, state);
        const Vec4f color = groupDropColor(view, state,
            resolveColor ? resolveColor(view) : Vec4f(0.3f, 0.3f, 0.3f, 1.f));

        // Request the context tooltip at the same point in the frame as an
        // ordinary node: before submitting the node. Pin/task tooltips drawn
        // later can still override it. This avoids a context-only one-frame lag
        // in hovered-node ownership.
        if (model && ed::GetHoveredNode() == state->getId() && !ed::GetHoveredPin()) {
            auto* tooltipModel = model;
            view->draw_tool_tip(tooltipModel, [this, tooltipModel]() {
                ImGui::PushTextWrapPos(ImGui::GetFontSize() * 25.0f);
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
                ImGui::PopTextWrapPos();
            });
        }

        const bool renderExpanded = expanded && childrenVisible(NodeEditor::getActiveProjection());
        ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(color[0], color[1], color[2], color[3]));
        // Expanded blocks/groups use the historical translucent coloured
        // panel: one large rectangle behind their internal graph, with a border
        // derived from the block colour instead of a generic white outline.
        ed::PushStyleColor(ed::StyleColor_GroupBg,
                           ImVec4(color[0], color[1], color[2],
                                  expanded ? (groupingTarget ? 0.52f : 0.28f) : color[3]));
        const float borderBoost = groupingTarget ? 0.22f : 0.12f;
        ed::PushStyleColor(ed::StyleColor_GroupBorder,
                           ImVec4(std::min(1.0f, color[0] + borderBoost),
                                  std::min(1.0f, color[1] + borderBoost),
                                  std::min(1.0f, color[2] + borderBoost),
                                  expanded ? (groupingTarget ? 0.95f : 0.78f) : 0.0f));
        // A compact ordinary node can be taller than its pre-draw pin-row
        // estimate. The backend retains its last *visual* extent; unlike an
        // expanded ChildCanvas, an ordinary node has no reduced hit rectangle.
        // Use that extent for parent fitting, but never use the hit rectangle
        // of a nested ChildCanvas as its visual extent.
        const auto childVisualExtent = [](const FrameNode* child) -> Vec2d {
            Vec2d result{
                child->measureTreeContentWidth() + size_padding_x(),
                child->measureCompactContentHeight()
            };
            if (!child->contextCanvas) {
                const ImVec2 rendered = ed::GetNodeSize(child->gui->getId());
                if (std::isfinite(rendered.x) && rendered.x > 0.0f)
                    result[0] = std::max(result[0], static_cast<double>(rendered.x));
                if (std::isfinite(rendered.y) && rendered.y > 0.0f)
                    result[1] = std::max(result[1], static_cast<double>(rendered.y));
            }
            if ((child->contextCanvas && child->expanded &&
                 child->childrenVisible(NodeEditor::getActiveProjection())) ||
                child->widgetOpen()) {
                const Vec2d requested = child->gui->p_size.getValue();
                result[0] = std::max(result[0], requested[0]);
                result[1] = std::max(result[1], requested[1]);
            }
            return result;
        };
        // Fit before submitting the native group rectangle. Previously the
        // callback changed p_position/p_size *after* BeginNode(), so the body
        // was painted using the old bounds while children used the new ones.
        // Do not fit during Ctrl-group dragging, where temporary free positions
        // must not mutate the container's persistent geometry.
        if (renderExpanded && !ImGui::GetIO().KeyCtrl && fitChildren) {
            for (FrameNode* child : children) {
                if (!child || !child->gui) continue;
                if (child->detached) ensureDetachedCanvasPlacement(child);
                else restoreAttachedCanvasPlacement(child);
            }
            std::vector<std::pair<BaseNodeGui*, Vec2d>> detachedFreePositions;
            for (FrameNode* child : children) {
                if (!child || !child->gui || !child->detached) continue;
                auto it = detachedCanvasPlacements.find(child->gui);
                if (it == detachedCanvasPlacements.end() || !it->second.freePositionIsAbsolute)
                    continue;
                detachedFreePositions.push_back({child->gui, child->gui->getPosition()});
                child->gui->setPosition(it->second.attachedRelativePosition);
            }
            fitChildren(view);
            for (auto& entry : detachedFreePositions)
                entry.first->setPosition(entry.second);
        }
        Vec2d const& position = state->p_position.getValue();
        Vec2d& persistentSize = state->p_size.beginEdit();
        // Collapsed contexts/groups are intrinsic objects.  Never use a stale
        // or zero p_size for their visible rectangle; p_size is reserved for
        // the expanded, user-resizable geometry and survives the collapse.
        Vec2d size = renderExpanded
                         ? persistentSize
                         : Vec2d{measureTreeContentWidth() + size_padding_x(),
                                 measureCompactContentHeight()};

        // The group rectangle is drawn at EndNode(), before drawChildren().
        // Resolve a useful expanded minimum *before* SetNodeSize so a freshly
        // opened block never flashes as a 1x1/zero panel and the translucent
        // background already encloses the visible internal graph this frame.
        if (renderExpanded) {
            size[0] = std::max(size[0], measureTreeContentWidth() + size_padding_x());
            size[1] = std::max(size[1], measureCompactContentHeight());
            // A model context has already fitted its children above. Repeating
            // the fit here with the entire compact-node height as a "header"
            // adds its pin rows a second time below graph-layout children.
            // Only presentation-only contexts need this fallback estimate.
            if (!fitChildren) {
                const double headerEstimate = measureCompactContentHeight();
                for (FrameNode* child : children) {
                    if (!child || !child->gui || child->detached) continue;
                    const Vec2d childPos = child->gui->p_position.getValue();
                    // Ordinary children use their actual native visual extent;
                    // expanded ChildCanvas children use their full requested size.
                    const Vec2d childSize = childVisualExtent(child);
                    size[0] = std::max(size[0], childPos[0] + childSize[0] + size_padding_x() + 12.0);
                    size[1] = std::max(size[1], childPos[1] + childSize[1] + headerEstimate + 15.0);
                }
            }
        }
        size[0] = std::max(1.0, size[0]);
        size[1] = std::max(1.0, size[1]);
        clearVisualNodeSize();
        ed::SetNodePosition(state->getId(), ImVec2(position[0], position[1]));
        const ImVec2 submittedSize(static_cast<float>(size[0]), static_cast<float>(size[1]));
        if (renderExpanded) {
            ed::SetGroupSize(state->getId(), submittedSize);
        } else {
            ed::SetNodeSize(state->getId(), submittedSize);
            // The same persistent node ID can switch from expanded GroupBg
            // to opaque collapsed NodeBg. Group() is otherwise sticky in the
            // native backend; clear it *only* on this explicit transition.
            ed::SetNodeIsGroup(state->getId(), false);
        }
        ed::BeginNode(state->getId());

        // Expanded ChildCanvas presentation has a full visual rectangle but only
        // its header/top rows should participate in ordinary node picking.
        // Submit the complete native Group() first so the backend draws exactly
        // the historical NodeBg/GroupBg/GroupBorder layers, then shrink only the
        // interaction rectangle after EndNode().
        const ImVec2 interactionContentOrigin = ImGui::GetCursorPos();
        ImVec2 submittedVisualSize(0.0f, 0.0f);
        if (renderExpanded) {
            submittedVisualSize = submittedSize;
            setVisualNodeSize(submittedVisualSize);
            ed::Group(submittedVisualSize);
        }
        ImVec2 origin = ImGui::GetCursorPos();
        bool requestedExpanded = expanded;
        bool expansionControlHovered = false;
        state->m_header_size[0] = drawHeader(view, innerWidth(size[0]),
                                             &requestedExpanded,
                                             &expansionControlHovered)
                                  + size_padding_x();

        const auto signalPins = resolvedSignalPins();
        const bool hasSignals = internalSignalRowCount(signalPins) > 0;
        const bool boundaryRows = !renderExpanded
            && (visibleBoundaryPinCount(boundaryInputsForDraw()) != 0
                || visibleBoundaryPinCount(boundaryOutputsForDraw()) != 0);
        const bool hasData = hasVisiblePins(inoutPins) || hasVisiblePins(inputPins)
                             || hasVisiblePins(outputPins) || boundaryRows || hasSignals;
        const bool hasTasks = hasVisiblePins(taskPins);
        if (hasData || hasTasks) drawSectionSeparator(size[0] - size_padding_x());
        double pinsWidth = 0;
        if (!renderExpanded) {
            if (hasData) pinsWidth = drawDataAndExportedPins(view, innerWidth(size[0]));
            if (hasData && hasTasks) drawSectionSeparator(size[0] - size_padding_x());
            if (hasTasks) pinsWidth = std::max(pinsWidth, drawPins(view, true));
            state->m_header_size[1] = ImGui::GetCursorPosY() - origin.y + size_padding_y();
            size[0] = stablePixel(std::max(size[0],
                                           std::max(state->m_header_size[0],
                                                    pinsWidth + size_padding_x())));
            size[1] = stablePixel(
                state->m_header_size[1] + NODE_BOTTOM_BREATHING_ROOM);
        } else {
            if (hasData) pinsWidth = drawPins(view, false);
            if (hasData && hasTasks) drawSectionSeparator(size[0] - size_padding_x());
            if (hasTasks) pinsWidth = std::max(pinsWidth, drawPins(view, true));
            state->m_header_size[1] = ImGui::GetCursorPosY() - origin.y + size_padding_y();
            if (!ImGui::GetIO().KeyCtrl) {
                // A detached ChildCanvas child stores its real position in
                // absolute canvas coordinates, so it must never be used directly
                // when fitting the parent. The placeholder keeps the old relative
                // slot; expose that slot temporarily to legacy fit callbacks and
                // use it directly in the generic fitting path.
                for (FrameNode* child : children) {
                    if (!child || !child->gui) continue;
                    if (child->detached) ensureDetachedCanvasPlacement(child);
                    else restoreAttachedCanvasPlacement(child);
                }

                // The GUI-owned fit callback already ran before BeginNode(),
                // making the visible background agree with the final bounds.
                // Pure presentation contexts have no callback; retain their
                // existing fallback child-fit calculation here.
                if (!fitChildren) {
                    double minChildX = 0.0;
                    for (FrameNode* child : children) {
                        if (!child || !child->gui) continue;
                        Vec2d childPos = child->gui->p_position.getValue();
                        if (child->detached) {
                            auto it = detachedCanvasPlacements.find(child->gui);
                            if (it != detachedCanvasPlacements.end())
                                childPos = it->second.attachedRelativePosition;
                        }
                        minChildX = std::min(minChildX, childPos[0]);
                    }
                    if (minChildX < 0.0) {
                        state->p_position.beginEdit()[0] += minChildX;
                        state->p_position.endEdit();
                        size[0] -= minChildX;
                        for (FrameNode* child : children) {
                            if (!child || !child->gui) continue;
                            if (child->detached) {
                                auto it = detachedCanvasPlacements.find(child->gui);
                                if (it != detachedCanvasPlacements.end())
                                    it->second.attachedRelativePosition[0] -= minChildX;
                            } else {
                                child->gui->translate({-minChildX, 0.0});
                            }
                        }
                    }
                    for (FrameNode* child : children) {
                        if (!child || !child->gui) continue;
                        Vec2d childPos = child->gui->p_position.getValue();
                        Vec2d childSize = childVisualExtent(child);
                        if (child->detached) {
                            auto it = detachedCanvasPlacements.find(child->gui);
                            if (it != detachedCanvasPlacements.end())
                                childPos = it->second.attachedRelativePosition;
                            // The placeholder is header-sized, not the detached
                            // real node's potentially much larger free rectangle.
                            childSize = {std::max(80.0, child->measureTreeContentWidth()),
                                         std::max(1.0, child->gui->getHeaderSize()[1])};
                        }
                        size[0] = std::max(size[0], childPos[0] + childSize[0] + size_padding_x() + 12);
                        size[1] = std::max(size[1], childPos[1] + childSize[1] + state->m_header_size[1] + 15);
                    }
                }
            }
            safeDummy(ImVec2(static_cast<float>(size[0] - size_padding_x()), 0.0f));
        }
        // Context/group background and border are rendered by the canvas
        // itself from the exact model-owned node rectangle.  Do not draw a
        // second ImDrawList rectangle in canvas coordinates here.

        ImVec2 interactiveSize(0.0f, 0.0f);
        if (renderExpanded) {
            const ImVec2 cursor = ImGui::GetCursorPos();
            const ImVec4 padding = ed::GetStyle().NodePadding;
            const float contentHeight = std::max(
                1.0f,
                cursor.y - interactionContentOrigin.y + padding.y + padding.w);
            interactiveSize = ImVec2(
                std::max(1.0f, submittedVisualSize.x),
                std::min(std::max(1.0f, submittedVisualSize.y), contentHeight));
        }

        // EndNode must see the full native Group() bounds so the visual layers
        // remain unchanged. Only afterwards reduce the backend node bounds used
        // by ProcessInteractions; FrameNode retains the complete visual extent.
        ed::EndNode();
        if (renderExpanded) {
            ed::SetNodeSize(state->getId(), interactiveSize);
            setVisualNodeSize(submittedVisualSize);
        }
        ed::PopStyleColor(3);
        // Reconcile against the visual rectangle, not the deliberately smaller
        // interaction rectangle used for click-through picking.
        const ImVec2 actualContentSize = renderExpanded
                                             ? visualNodeSize()
                                             : ed::GetNodeSize(state->getId());
        size[0] = stablePixel(std::max({size[0], state->m_header_size[0],
                                       static_cast<double>(actualContentSize.x)}));
        size[1] = stablePixel(std::max({size[1], state->m_header_size[1] + NODE_BOTTOM_BREATHING_ROOM,
                                       static_cast<double>(actualContentSize.y)}));

        if (renderExpanded) {
            drawExportedPins(view);
            drawChildren(view, state->p_position.getValue() + Vec2d(0, state->m_header_size[1]));
        }
        // In the new interaction contract a collapsed block/context is an
        // intrinsic compact object. Its stored rectangle is editable only while
        // the block is expanded and its internal graph is visible.
        if (renderExpanded && drawContextResize && !expansionControlHovered) {
            const ImVec2 resizePosition = ed::GetNodePosition(state->getId());
            const ImVec2 resizeSize = visualNodeSize();
            drawContextResize(view, resizePosition, resizeSize);
        }
        if (renderExpanded) persistentSize = size;
        state->p_size.endEdit();

        // Apply expand/shrink only after the size edit opened above has ended.
        // The next frame is rebuilt from the persistent state and naturally
        // switches between collapsed and ChildCanvas rendering.
        if (requestedExpanded != expanded) {
            if (setExpanded) {
                setExpanded(requestedExpanded);
            } else if (auto* expandable = dynamic_cast<ExpandableNodeGui*>(state)) {
                if (expandable->isExpanded() != requestedExpanded) {
                    if (requestedExpanded) expandable->expand();
                    else expandable->shrink();
                }
            }
        }

        ImVec2 absolute = ed::GetNodePosition(state->getId());
        state->m_absolute_position = Vec2d(absolute.x, absolute.y);
        return;
    }

    // Ordinary nodes share one header/data/task/widget section layout.
    auto* state = gui;
    if (!view->registerNodeId(state->m_ID))
        return;

    // The free drag overrides only the drawn position, never p_position
    // or the node's ownership and proxy links.
    const Vec2d position = floatingGroupDrag
        ? floatingGroupPosition : state->p_position.getValue();
    Vec2d& persistentSize = state->p_size.beginEdit();
    const bool openWidget = widget && widgetOpen();
    const bool compactWidget = !openWidget;
    const bool compactChild = parent && compactWidget
                              && !childPinVisualsVisible(*this);
    ScopedCompactNodePadding compactPadding(compactChild && compactTreeHeader(*this));

    // Ordinary nodes have one compact intrinsic geometry unless their widget
    // is explicitly unfolded.  Nodes without widgets therefore never inherit
    // a stale/zero p_size and are never resizable.  An unfolded widget restores
    // the remembered user-resizable p_size.
    const Vec2d intrinsicSize = compactChild
        ? measureFoldedChildSize()
        : Vec2d{measureTreeContentWidth() + size_padding_x(),
                measureCompactContentHeight()};
    Vec2d renderSize = compactWidget ? intrinsicSize : persistentSize;
    renderSize[0] = geometry::reconcileExtent(
        renderSize[0], intrinsicSize[0], 0.0);
    if (compactWidget) renderSize[1] = std::max(renderSize[1], intrinsicSize[1]);
    if (openWidget) renderSize[1] = std::max(renderSize[1], 180.0);
    if (model && ed::GetHoveredNode() == state->getId() && !ed::GetHoveredPin()) {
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

    Vec4f color = groupDropColor(view, gui,
        resolveColor ? resolveColor(view) : Vec4f(0.3f, 0.3f, 0.3f, 1.f));
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(color[0], color[1], color[2], color[3]));
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, color[3]);
    ed::SetNodePosition(state->getId(), ImVec2(position[0], position[1]));
    ed::SetNodeSize(state->getId(), ImVec2(static_cast<float>(renderSize[0]), static_cast<float>(renderSize[1])));
    // Ordinary/preview nodes can reuse an id previously submitted as a group.
    // Reset that backend-only state before BeginNode so resolveColor remains
    // the single source of truth for their background.
    ed::SetNodeIsGroup(state->getId(), false);
    ed::BeginNode(state->m_ID);
    ImVec2 origin = ImGui::GetCursorPos();
    safeDummy(ImVec2(static_cast<float>(renderSize[0] - size_padding_x()),
                     static_cast<float>(renderSize[1] - size_padding_y())));
    ImGui::SetCursorPos(origin);

    state->m_header_size[0] = drawHeader(view, static_cast<float>(renderSize[0] - size_padding_x())) + size_padding_x();
    state->m_header_size[1] = ImGui::GetCursorPosY() - origin.y + size_padding_y();
    std::vector<FramePin*> dataPins;
    dataPins.reserve(inoutPins.size() + inputPins.size() + outputPins.size());
    for (FramePin* pin : inoutPins) dataPins.push_back(pin);
    for (FramePin* pin : inputPins) dataPins.push_back(pin);
    for (FramePin* pin : outputPins) dataPins.push_back(pin);
    const auto signalPins = resolvedSignalPins();
    const bool hasSignals = internalSignalRowCount(signalPins) > 0;
    const bool hasBoundary = (visibleBoundaryPinCount(boundaryInputsForDraw()) != 0) || (visibleBoundaryPinCount(boundaryOutputsForDraw()) != 0);
    const bool hasData = hasVisiblePins(dataPins) || hasBoundary || hasSignals;
    const bool hasTasks = hasVisiblePins(taskPins);
    const bool hasWidgetSection = widgetOpen();
    if (!compactChild && (hasData || hasTasks || hasWidgetSection))
        drawSectionSeparator(renderSize[0] - size_padding_x());

    ImVec2 pinOrigin = ImGui::GetCursorPos();
    double pinWidth = 0;
    if (compactChild) {
        drawCompactPinAnchors(view, origin, innerWidth(renderSize[0]),
                              ImGui::GetCursorPosY() - origin.y);
    } else {
        pinWidth = hasData
                       ? (hasBoundary ? drawDataAndExportedPins(view, innerWidth(renderSize[0]))
                                      : FramePin::drawList(view, dataPins, innerWidth(renderSize[0]), &signalPins))
                       : 0;
        if (hasData && hasTasks) drawSectionSeparator(renderSize[0] - size_padding_x());
        if (hasTasks) pinWidth = std::max(pinWidth, FramePin::drawList(view, taskPins, innerWidth(renderSize[0])));
    }
    if (hasWidgetSection && (hasData || hasTasks))
        drawSectionSeparator(renderSize[0] - size_padding_x());
    state->m_header_size[0] = std::max(state->m_header_size[0],
                                       pinWidth + size_padding_x());
    state->m_header_size[1] += ImGui::GetCursorPosY() - pinOrigin.y;
    if (hasWidgetSection) {
        const float widgetY = ImGui::GetCursorPosY();
        // Widget drawing is handled exclusively by renderWidget() after
        // node submission, with one canvas-to-screen conversion.
        ImGui::SetCursorPosY(widgetY);
        ImGui::Dummy(ImVec2(0, 0));
    }

    renderSize[0] = stablePixel(std::max(renderSize[0], state->m_header_size[0]));
    renderSize[1] = stablePixel(std::max(
        renderSize[1], state->m_header_size[1] + NODE_BOTTOM_BREATHING_ROOM));
    safeDummy(ImVec2(0.0f, static_cast<float>(NODE_BOTTOM_BREATHING_ROOM)));
    ImGui::Dummy(ImVec2(0, 0));
    ed::EndNode();
    ImGui::PopStyleVar();
    ed::PopStyleColor();

    // The compact geometry is intrinsic (not user-resizable), but it is still
    // the *actual persisted size*. Without this update a compact node retains
    // its default p_size={0,0}, even though the backend submitted a valid box.
    // Include native measured extents as ImGui may grow the box to fit pins or
    // spacing after SetNodeSize. This never drives compact rendering next frame:
    // compact nodes always recompute their intrinsic dimensions above.
    const ImVec2 actualSize = ed::GetNodeSize(state->getId());
    // Compact nodes persist their measured intrinsic size. An opened widget,
    // however, is user-resizable: its table contents must not grow p_size.
    // The fixed child viewport above confines its layout, while drawResize()
    // remains responsible for deliberate user changes to the node extent.
    if (!openWidget && std::isfinite(actualSize.x) && std::isfinite(actualSize.y)) {
        renderSize[0] = stablePixel(std::max(renderSize[0], static_cast<double>(actualSize.x)));
        renderSize[1] = stablePixel(std::max(renderSize[1], static_cast<double>(actualSize.y)));
    }
    persistentSize = renderSize;

    // Resize is intentionally exclusive to an unfolded widget. Plain nodes and
    // folded widget nodes remain intrinsic-size objects.
    if (openWidget && drawResize) drawResize(view);
    state->p_size.endEdit();
    ImVec2 absolute = ed::GetNodePosition(state->getId());
    state->m_absolute_position = Vec2d(absolute.x, absolute.y);
}

void FrameNode::renderWidget(int /*tabsY*/, BaseNodeViewer* /*view*/) const {
    // Widgets are rendered inline while their node is the active ImGui window.
    // Keeping this compatibility hook as a no-op avoids cross-window BeginChild
    // stacks and guarantees previews can never feed back into node geometry.
}

void FrameNode::collectLinks(std::unordered_set<LinkGui*>& links) const {
    // Traverse the resolved presentation hierarchy, not factories/model APIs.
    for (FramePin* pin : pins)
        pin->collectLinks(links);
    // A folded context deliberately has no transient FrameNode records for its
    // descendants. Its model links still have to be discovered so cross-boundary
    // connections can be routed to the context's visible proxy sockets.
    if (childrenPruned && gui)
        gui->get_links(links);
    for (FrameNode* child : children)
        child->collectLinks(links);
}

// Native SOFA links are presentation-only relations between object accessors.
// Prefer the semantically expected side (output for the source, input for the
// target), but fall back to the opposite side: SOFA object accessors are often
// output-only even when they are the target of a BaseLink.
static BaseSocket* presentationLinkSocket(FramePin* pin, bool source) {
    if (!pin) return nullptr;
    BaseSocket* preferred = source ? pin->outputSocket : pin->inputSocket;
    if (preferred) return preferred;
    return source ? pin->inputSocket : pin->outputSocket;
}

void EditorFrameGraph::clear() {
    // Destroy the previous frame scene and every lookup derived from it. Clear
    // pointer indexes before storage so no stale address can be queried while
    // the new scene is being assembled.
    m_links.clear();
    m_linkIndex.clear();
    m_connectedPresentationNodes.clear();
    m_sofaVisualProxyRoutes.clear();
    m_sofaProxyVisualOwners.clear();
    m_pinIndex.clear();
    m_pinRecordIndex.clear();
    m_pinGuiIndex.clear();
    m_guiIndex.clear();
    m_nodeIndex.clear();
    m_nodeGuiIndex.clear();
    m_roots.clear();
    m_contextNode = nullptr;
    m_focusedFrame = nullptr;
    m_mixedNodes.clear();
    m_dataNodes.clear();
    m_taskNodes.clear();
    m_mixedLinks.clear();
    m_dataLinks.clear();
    m_taskLinks.clear();
    m_linkStorage.clear();
    m_signalLinkStorage.clear();
    m_pendingPresentationLinks.clear();
    m_presentationLinks.clear();
    m_pinStorage.clear();
    m_nodeStorage.clear();
}

void EditorFrameGraph::build(core::ContainerContext* context, BaseNodeGui* focusedGui) {
    // Reclaim stale *display* state before materializing the current live graph.
    // Model and connection records themselves remain transient per-build.
    pruneDeadPresentationState();
    // Start a new visibility epoch before resolving anything. Connections
    // discovered later can then force a socket visible for this complete frame
    // without leaking that transient decision into the next one.
    {
        clear();
        m_focusedGui = focusedGui;
        m_focusResolved = false;
        BaseSocket::beginVisibilityFrame();
    }
    if (!context)
        return;

    // First materialization pass: build the node/pin records and all lookup
    // indexes. The currently opened context is retained as m_contextNode but
    // its children become the visible canvas roots.
    {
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
    }
    // A SOFA subframe has real data/children but no separate ASSIST model
    // ContainerContext. Re-root this transient presentation instead of
    // changing model parenting or the saved Tree View layout.
    if (m_focusedGui) {
        std::unordered_set<const FrameNode*> visited;
        std::function<FrameNode*(FrameNode*)> locate = [&](FrameNode* node) -> FrameNode* {
            if (!node || !visited.insert(node).second) return nullptr;
            if (node->gui == m_focusedGui) return node;
            for (FrameNode* child : node->children)
                if (auto* match = locate(child)) return match;
            return nullptr;
        };
        FrameNode* focused = m_contextNode ? locate(m_contextNode) : nullptr;
        if (!focused)
            for (FrameNode* root : m_roots)
                if ((focused = locate(root))) break;
        if (focused) {
            m_focusResolved = true;
            m_focusedFrame = focused;
            // SofaNodeRefGui already forces the full focus path to materialize
            // during buildFrame(). The opened node is now the CONTEXT, not a
            // visible node: it must not draw its own coloured rectangle around
            // its children. This matches ASSIST ContainerContext navigation.
            focused->forceChildren = true;
            focused->expanded = true; // presentation only; don't change is_expanded
            m_roots = focused->children;
        }
    }

    // Only the active context is a graph. A child context is a Tree preview
    // regardless of its persistent GUI layout. Do not mutate that layout.
    {
        auto projectTree = [&](auto&& self, FrameNode* frame, bool top) -> void {
            if (!frame || !frame->gui) return;
            // Ordinary components can have NoLayout in the free canvas, but
            // when rendered as children of a preview tree they are real tree
            // leaves. Leaving them as NoLayout gave them a borrowed tree-column
            // width without the matching layout semantics and validation.
            const bool container = frame->expandable || frame->contextCanvas ||
                frame->childrenPruned || !frame->children.empty();
            if (container)
                frame->layout = top ? FrameNodeLayout::TreeRoot
                                    : FrameNodeLayout::TreeBranch;
            else if (!top)
                frame->layout = FrameNodeLayout::TreeLeaf;
            frame->contextCanvas = false;
            for (FrameNode* child : frame->children)
                self(self, child, false);
        };
        for (FrameNode* frame : m_roots)
            if (frame &&
                containerDrawingMode(frame->layout) == ContainerDrawingMode::Preview &&
                (frame->expandable || frame->childrenPruned ||
                 !frame->children.empty()))
                projectTree(projectTree, frame, true);
    }

    // Give persistent pin GUIs a chance to select layout, label and endpoints
    // only after all base FramePin records exist.
    {
        for (FramePin& pin : m_pinStorage)
            if (pin.gui) pin.gui->buildFrame(pin);
    }

    // Task rows contain child pins. Resolve these pointers through the indexes
    // instead of querying factories during FramePin::draw.
    {
    for (FramePin& pin : m_pinStorage) {
        if (!pin.task) continue;
        for (auto* owner : pin.taskInputModels)
            if (auto found = m_pinRecordIndex.find(owner); found != m_pinRecordIndex.end())
                if (std::find(pin.taskInputs.begin(), pin.taskInputs.end(), found->second) == pin.taskInputs.end()) {
                    pin.taskInputs.push_back(found->second);
                    // Task child pins are rendered inside the task's node, not
                    // as ownerless global endpoints. Keep their visual owner
                    // aligned with the task which actually owns the model.
                    if (found->second && !found->second->ownerNode)
                        found->second->ownerNode = pin.ownerNode;
                }
        for (auto* owner : pin.taskOutputModels)
            if (auto found = m_pinRecordIndex.find(owner); found != m_pinRecordIndex.end())
                if (std::find(pin.taskOutputs.begin(), pin.taskOutputs.end(), found->second) == pin.taskOutputs.end()) {
                    pin.taskOutputs.push_back(found->second);
                    if (found->second && !found->second->ownerNode)
                        found->second->ownerNode = pin.ownerNode;
                }
    }
    }
    // Node-specific configuration runs after pin configuration. SOFA and other
    // plugins may add presentation-only children/pins here. `configured`
    // prevents a model record reused by a plugin hierarchy from being applied
    // twice.
    {
    for (FrameNode& node : m_nodeStorage) {
        if (node.gui && !node.configured) node.gui->buildFrame(node);
        node.configured = true;
    }
    }

    // Route every TreeView export to the deepest presentation row which is
    // actually visible. This is deliberately a post-build pass: only now are
    // plugin-created SOFA children, folded branches and ordinary ASSIST data
    // leaves all represented by the same FrameNode hierarchy.
    //
    // The persistent model proxy remains untouched. We only move its visual
    // endpoint and teach link routing which displayed socket represents it.
    {
        struct BoundaryWork {
            FrameNode* node = nullptr;
            std::vector<FramePin*> inputs;
            std::vector<FramePin*> outputs;
        };
        std::vector<BoundaryWork> work;
        std::unordered_set<FrameNode*> visited;
        std::function<void(FrameNode*)> collectBoundaries = [&](FrameNode* node) {
            if (!node || !visited.insert(node).second) return;
            if (!node->filterSofaGraphBoundary &&
                containerDrawingMode(node->layout) == ContainerDrawingMode::Preview &&
                node->expanded && node->childrenVisible(NodeEditor::getActiveProjection()) &&
                (!node->contextInputs.empty() || !node->contextOutputs.empty())) {
                // Snapshot before ancestors inject their displayed proxy into
                // a descendant. Injected aliases are presentation, not a new
                // logical boundary to process recursively.
                work.push_back({node, node->contextInputs, node->contextOutputs});
            }
            for (FrameNode* child : node->children) collectBoundaries(child);
        };
        for (FrameNode* root : m_roots) collectBoundaries(root);

        auto resolveTarget = [](core::BaseConnectable* value) {
            std::unordered_set<core::BaseConnectable*> seen;
            while (auto* proxy = dynamic_cast<core::BaseProxy*>(value)) {
                if (!seen.insert(value).second)
                    return static_cast<core::BaseConnectable*>(nullptr);
                value = proxy->getConnectable();
            }
            return value;
        };
        auto deepestVisibleHost = [&](FrameNode* boundary,
                                      core::BaseConnectable* target) {
            auto* owner = dynamic_cast<core::InternalDataOwner*>(target);
            auto pinIt = owner ? m_pinRecordIndex.find(owner) : m_pinRecordIndex.end();
            FrameNode* targetNode = pinIt != m_pinRecordIndex.end()
                ? pinIt->second->ownerNode : nullptr;
            // Some indirect task/data pins have a FramePin but no direct
            // ownerNode. Resolve their owning model node before retaining a
            // duplicate proxy on the expanded TreeView boundary.
            if (!targetNode && target) {
                if (auto* owner = target->getConnectableOwner()) {
                    if (auto* ownerNode = dynamic_cast<core::BaseNode*>(owner)) {
                        auto found = m_nodeIndex.find(ownerNode);
                        if (found != m_nodeIndex.end())
                            targetNode = found->second;
                    }
                }
            }
            if (!targetNode) return boundary;

            std::vector<FrameNode*> path;
            for (FrameNode* current = targetNode;
                 current && current != boundary; current = current->parent)
                path.push_back(current);
            FrameNode* top = targetNode;
            while (top && top != boundary) top = top->parent;
            if (top != boundary) return boundary;

            std::reverse(path.begin(), path.end());
            FrameNode* visible = boundary;
            for (FrameNode* candidate : path) {
                // A materialized child with NoLayout can still be rendered
                // as a row by its TreeView parent. NoLayout alone must not
                // prevent promotion of a public proxy to that visible row.
                if (!visible->childrenVisible(NodeEditor::getActiveProjection()) ||
                    !candidate || !candidate->gui ||
                    !candidate->gui->p_visible.getValue())
                    break;
                visible = candidate;
            }
            return visible;
        };

        using DisplayedProxy = std::pair<FramePin*, FrameNode*>;
        std::unordered_map<core::BaseConnectable*, DisplayedProxy> displayedInputs;
        std::unordered_map<core::BaseConnectable*, DisplayedProxy> displayedOutputs;
        for (BoundaryWork& boundary : work) {
            FrameNode* node = boundary.node;
            node->filterSofaGraphBoundary = true;
            node->sofaGraphInputProxies.clear();
            node->sofaGraphOutputProxies.clear();

            auto place = [&](const std::vector<FramePin*>& proxies, bool input) {
                auto& displayed = input ? displayedInputs : displayedOutputs;
                auto& retained = input ? node->sofaGraphInputProxies
                                       : node->sofaGraphOutputProxies;
                for (FramePin* proxyPin : proxies) {
                    if (!proxyPin || !proxyPin->model || !proxyPin->externalGui)
                        continue;
                    auto* proxy = dynamic_cast<core::BaseProxy*>(proxyPin->model);
                    core::BaseConnectable* target = proxy
                        ? resolveTarget(proxy->getConnectable()) : nullptr;
                    if (!target) {
                        retained.push_back(proxyPin);
                        continue;
                    }

                    if (auto existing = displayed.find(target);
                        existing != displayed.end()) {
                        // Several nested block boundaries may export the same
                        // data. Keep one icon at the leaf and route every
                        // logical ancestor proxy to that displayed socket.
                        registerSofaVisualProxy(target, proxyPin,
                                                existing->second.second,
                                                existing->second.first);
                        continue;
                    }

                    FrameNode* host = deepestVisibleHost(node, target);
                    if (!host || host == node) {
                        retained.push_back(proxyPin);
                        host = node;
                    } else {
                        auto& hostBoundary = input ? host->contextInputs
                                                   : host->contextOutputs;
                        if (std::find(hostBoundary.begin(), hostBoundary.end(), proxyPin)
                            == hostBoundary.end())
                            hostBoundary.push_back(proxyPin);
                        auto& routed = input ? host->hiddenSofaInputProxies
                                             : host->hiddenSofaOutputProxies;
                        if (std::find(routed.begin(), routed.end(), proxyPin)
                            == routed.end())
                            routed.push_back(proxyPin);
                        host->directPins.erase(std::remove_if(
                            host->directPins.begin(), host->directPins.end(),
                            [target](FramePin* raw) {
                                return raw && raw->model == target;
                            }), host->directPins.end());
                    }
                    displayed.emplace(target, DisplayedProxy{proxyPin, host});
                    registerSofaVisualProxy(target, proxyPin, host);
                }
            };
            place(boundary.inputs, true);
            place(boundary.outputs, false);
        }
    }
    // Compare persistent node positions independently of the camera transform.
    // This revision gates only context-boundary proxy ordering; ordinary node and
    // TaskNode pins retain their per-frame connection-aware ordering.
    detectNodePositionChanges();

    // Labels/layouts are now final.  Re-finalize the complete presentation
    // hierarchy, not only m_nodeStorage: SOFA creates presentation-only child
    // FrameNodes via FrameNode::addChild(), and those rows otherwise keep the
    // provisional order computed before their FramePins were configured.
    {
    std::unordered_set<FrameNode*> finalizedNodes;
    std::function<void(FrameNode*)> finalizeTree = [&](FrameNode* node) {
        if (!node || !finalizedNodes.insert(node).second) return;
        node->finalizePins();
        for (FrameNode* child : node->children) finalizeTree(child);
    };
    if (m_contextNode) finalizeTree(m_contextNode);
    for (FrameNode* root : m_roots) finalizeTree(root);
    for (FrameNode& node : m_nodeStorage) finalizeTree(&node);
    }
    {
    for (FramePin& pin : m_pinStorage) {
        sortPinsByConnections(pin.taskInputs, this);
        sortPinsByConnections(pin.taskOutputs, this);
    }
    }
    // Links are deliberately last: every endpoint now has a FramePin record.
    // notify_connection_to_sockets() establishes forced visibility before the
    // first node is rendered, eliminating traversal-order flicker.
    {
        collectLinks();
        // Make exported original sockets visible BEFORE rendering. This is
        // independent of mouse hover and applies to ASSIST and SOFA nodes.
        std::unordered_set<FrameNode*> visitedPublicNodes;
        std::function<void(FrameNode*)> revealPublicNodes = [&](FrameNode* node) {
            if (!node || !visitedPublicNodes.insert(node).second) return;
            if (node->parent)
                for (BaseSocket* socket : externallyConnectedChildSockets(*node))
                    if (socket) socket->revealForCurrentFrame();
            for (FrameNode* child : node->children) revealPublicNodes(child);
        };
        if (m_focusedFrame) revealPublicNodes(m_focusedFrame);
        for (FrameNode* root : m_roots) revealPublicNodes(root);
        std::unordered_set<std::uintptr_t> presentationIds;
        std::size_t presentationMissing = 0, presentationPolicy = 0,
                    presentationFocus = 0, presentationDuplicate = 0;
        for (const auto& pending : m_pendingPresentationLinks) {
            auto sourceIt = m_pinRecordIndex.find(pending.source);
            auto targetIt = m_pinRecordIndex.find(pending.target);
            if (sourceIt == m_pinRecordIndex.end() || targetIt == m_pinRecordIndex.end()) {
                ++presentationMissing;
                continue;
            }
            std::uintptr_t value = reinterpret_cast<std::uintptr_t>(pending.identity);
            value ^= (pending.index + 1) * std::uintptr_t{0x9e3779b97f4a7c15ULL};
            if (!value || !presentationIds.insert(value).second) {
                ++presentationDuplicate;
                continue;
            }
            FramePin* source = sourceIt->second;
            FramePin* target = targetIt->second;
            const FrameNode* sourceNode = source ? source->ownerNode : nullptr;
            const FrameNode* targetNode = target ? target->ownerNode : nullptr;
            BaseSocket* sourceSocket = presentationLinkSocket(source, true);
            BaseSocket* targetSocket = presentationLinkSocket(target, false);
            if (!sourceSocket || !targetSocket || sourceSocket == targetSocket) {
                ++presentationMissing;
                continue;
            }
            if (!presentationInternalLinkAllowed(sourceNode, targetNode, false)) {
                ++presentationPolicy;
                continue;
            }
            if (m_focusedFrame &&
                (!insideOpenedFrame(m_focusedFrame, sourceNode) ||
                 !insideOpenedFrame(m_focusedFrame, targetNode))) {
                ++presentationFocus;
                continue;
            }
            m_presentationLinks.push_back({ed::LinkId(value), source, target});
            if (sourceNode) m_connectedPresentationNodes.insert(sourceNode);
            if (targetNode) m_connectedPresentationNodes.insert(targetNode);
            // Reveal the actual socket chosen for each endpoint. This matters
            // for SOFA object accessors, whose interface GUI exposes only an
            // output socket even when the object is the target of a BaseLink.
            sourceSocket->revealForCurrentFrame();
            targetSocket->revealForCurrentFrame();
        }
        if (!m_pendingPresentationLinks.empty() && m_presentationLinks.empty())
            std::cerr << "presentation resolution: missing=" << presentationMissing
                      << " duplicate=" << presentationDuplicate
                      << " policy=" << presentationPolicy
                      << " focus=" << presentationFocus << '\n';

        // Ordinary socket notification intentionally ignores SOFA->SOFA
        // connections to avoid clutter in a tree. In a genuine graph, reveal
        // the endpoints of every permitted data link for this frame only.
        // Evaluate the same resolved presentation policy used by FrameLink::draw
        // *before* drawing nodes, otherwise connected pins cannot be drawn.
        // The opened node is no longer in m_roots. Keep it as the
        // connectivity boundary for internal-link visibility.
        const FrameNode* opened = m_focusedFrame;
        for (const FrameLink& link : m_linkStorage) {
            if (!link.gui || !link.input || !link.output) continue;
            const SofaResolvedLinkRoute route = resolveSofaLinkRoute(link);
            if (!presentationInternalLinkAllowed(
                    route.visibleInput, route.visibleOutput,
                    route.crossesSofaProxyBoundary))
                continue;
            if (opened &&
                (!insideOpenedFrame(opened, route.visibleInput) ||
                 !insideOpenedFrame(opened, route.visibleOutput)))
                continue;
            // A private proxy bridge by itself is not a user connection.
            const auto internalProxySocket = [](BaseSocket* socket) {
                auto* proxy = socket
                    ? dynamic_cast<BaseExternalNodePin*>(socket->get_pin()) : nullptr;
                return proxy && socket == proxy->getInternalSocket();
            };
            if (EditorFrameGraph::accepts(NodeEditor::getActiveProjection(), link.domain)
                && !internalProxySocket(link.gui->getInputSocket())
                && !internalProxySocket(link.gui->getOutputSocket())) {
                if (route.visibleInput) m_connectedPresentationNodes.insert(route.visibleInput);
                if (route.visibleOutput) m_connectedPresentationNodes.insert(route.visibleOutput);
            }
            // Visibility follows the resolved presentation, not the mere
            // existence of a model connection. In particular, a SOFA link
            // wholly contained in one TreeView must neither draw a cable nor
            // reveal its `position` row. Graph mode reaches this point and
            // intentionally reveals both endpoints below.
            link.gui->notify_connection_to_sockets();
            if (auto* socket = link.gui->getInputSocket())
                socket->revealForCurrentFrame();
            if (auto* socket = link.gui->getOutputSocket())
                socket->revealForCurrentFrame();
            // SOFA->SOFA notifications intentionally do not force raw data
            // visible. When the route terminates on a public folded-boundary
            // proxy, reveal that actual displayed socket before node drawing.
            if (route.crossesSofaProxyBoundary) {
                if (route.input.inputSocket)
                    route.input.inputSocket->revealForCurrentFrame();
                if (route.output.outputSocket)
                    route.output.outputSocket->revealForCurrentFrame();
            }
        }
    }
    {
        // Synthetic internal-signal links are drawn only in TaskFlow. Do not
        // traverse every SOFA signal owner in mixed/data canvases.
        if (NodeEditor::getActiveProjection() == GraphProjection::TaskFlow)
            collectInternalSignalLinks();
        else
            m_signalLinkStorage.clear();
    }
    // Layout is also a scene-build concern. Rendering only consumes the final
    // positions and must not initiate model traversal or placement work.
    {
        if (!m_contextNode)
            UpdateLayout::initialize_missing_layout(context);
    }

    // Cache filtered views once so mixed and split canvases read the same
    // resolved scene without reclassifying nodes during draw.
    {
        rebuildProjections();
    }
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
    frameNode.graph = this;
    frameNode.model = node;
    frameNode.gui = gui;
    frameNode.parent = parent;
    frameNode.forceChildren = forceChildren;
    frameNode.domain = classifyNode(node);
    frameNode.widget = visual::get_widget(node);
    // Generic defaults are resolved during scene construction. Specialized
    // NodeGui::buildFrame implementations may override them declaratively.
    frameNode.title = node->getName();
    frameNode.subtitle = node->getClassName();
    m_guiIndex.emplace(node, gui);
    m_nodeIndex.emplace(node, &frameNode);
    m_nodeGuiIndex.emplace(gui, &frameNode);

    gui->buildFrame(frameNode);

    // ChildCanvas rendering already obeys FrameNode::expanded, but plugin GUI
    // implementations are allowed to configure the transient frame themselves.
    // Keep the generic renderer robust when an ExpandableNodeGui marks a frame
    // expandable/contextCanvas without installing setExpanded (SOFA node refs
    // are one such presentation path).  Normalize both the snapshot state and
    // the mutation callback from the persistent ExpandableNodeGui here.
    // SOFA task/context wrappers are expandable even in TreeRoot and
    // TreeBranch layouts. Binding only ChildCanvas dropped their disclosure
    // arrow until users manually switched to childRectangle.
    if (auto* expandable = dynamic_cast<ExpandableNodeGui*>(gui)) {
            frameNode.expandable = true;
            frameNode.expanded = frameNode.forceChildren || expandable->isExpanded();
            if (!frameNode.setExpanded) {
                frameNode.setExpanded = [expandable](bool expanded) {
                    if (expandable->isExpanded() == expanded) return;
                    if (expanded) expandable->expand();
                    else expandable->shrink();
                };
            }
    }

    frameNode.configured = true;
    // The complete resolved hierarchy is finalized in the global final pass,
    // after every pin GUI was configured and all SOFA children were added.

    if (frameNode.domain == GraphDomain::None)
        frameNode.domain = GraphDomain::Data | GraphDomain::Task;

    // Collapsed contexts normally omit their children. forceChildren is used
    // for the context currently opened by NodeView, whose children are roots.
    const bool materializeChildren = forceChildren || gui->frameChildrenVisible()
        || (NodeEditor::getActiveProjection() == GraphProjection::TaskFlow
            && frameNode.taskProjectionShowsChildren);
    const auto frameChildren = gui->frameChildren();
    frameNode.childrenPruned = !materializeChildren && !frameChildren.empty();
    if (materializeChildren)
        for (auto* child : frameChildren)
            if (auto* childRecord = addNode(child, &frameNode))
                frameNode.children.push_back(childRecord);

    // A child with a saved ChildCanvas layout is still a TreeBranch when its
    // visible parent is a preview. Override the *transient* drawing role,
    // never the persistent NodeGui layout. This applies to ordinary ASSIST
    // blocks/groups and SOFA plugin-created descendants alike.
    // The opened context is exempt: its children become independent graph
    // roots, not nested preview rows.
    if (!forceChildren &&
        containerDrawingMode(frameNode.layout) == ContainerDrawingMode::Preview) {
        const auto projectChild = [&](auto&& self, FrameNode* child) -> void {
            if (!child || child->layout == FrameNodeLayout::NoLayout) return;
            const bool branch = child->expandable || child->childrenPruned
                || !child->children.empty()
                || (child->model && dynamic_cast<core::BaseNodeContext*>(child->model));
            child->layout = branch ? FrameNodeLayout::TreeBranch
                                   : FrameNodeLayout::TreeLeaf;
            child->contextCanvas = false;
            for (FrameNode* descendant : child->children)
                self(self, descendant);
        };
        for (FrameNode* child : frameNode.children)
            projectChild(projectChild, child);
    }
    return &frameNode;
}

void EditorFrameGraph::prepareDrawLists(FrameNode& node) {
    // Preserve collection order within each semantic section. Exported
    // boundary and header pins have separate lists and are not duplicated here.
    node.finalizePins();
}

void EditorFrameGraph::registerSofaVisualProxy(
    core::BaseConnectable* real, FramePin* proxy, FrameNode* visibleNode,
    FramePin* displayedProxy) {
    if (!real || !proxy || !proxy->externalGui || !visibleNode) return;
    FramePin* displayed = displayedProxy ? displayedProxy : proxy;
    if (!displayed->externalGui) return;
    auto& route = m_sofaVisualProxyRoutes[real];
    route.visibleNode = visibleNode;
    route.inputSocket = nullptr;
    route.outputSocket = nullptr;
    if (displayed->gui && displayed->gui->getPinType() == NodePinGui::PIN_INPUT)
        route.inputSocket = displayed->externalGui->getExternalSocket();
    if (displayed->gui && displayed->gui->getPinType() == NodePinGui::PIN_OUTPUT)
        route.outputSocket = displayed->externalGui->getExternalSocket();
    m_sofaProxyVisualOwners[proxy->gui] = route;
    if (displayed->gui) m_sofaProxyVisualOwners[displayed->gui] = route;
}

void EditorFrameGraph::registerPresentationLink(
    const void* identity, std::size_t index, core::InternalDataOwner* source,
    core::InternalDataOwner* target) {
    if (identity && source && target)
        m_pendingPresentationLinks.push_back({identity, index, source, target});
}

void EditorFrameGraph::drawPresentationLinks(BaseNodeViewer* view) const {
    if (!view) return;
    for (const auto& link : m_presentationLinks) {
        if (!link.source || !link.target) continue;
        BaseSocket* sourceSocket = presentationLinkSocket(link.source, true);
        BaseSocket* targetSocket = presentationLinkSocket(link.target, false);
        if (!sourceSocket || !targetSocket || sourceSocket == targetSocket) continue;
        const FrameNode* sourceNode = link.source->ownerNode;
        const FrameNode* targetNode = link.target->ownerNode;
        if (!presentationInternalLinkAllowed(sourceNode, targetNode, false)) continue;
        if (m_focusResolved && m_focusedFrame &&
            (!insideOpenedFrame(m_focusedFrame, sourceNode) ||
             !insideOpenedFrame(m_focusedFrame, targetNode)))
            continue;
        if (!view->hasDrawnPin(sourceSocket->getId()) ||
            !view->hasDrawnPin(targetSocket->getId()))
            continue;
        if (!view->registerLinkId(link.id)) continue;
        ed::Link(link.id, sourceSocket->getId(), targetSocket->getId(),
                 ImVec4(0.68f, 0.78f, 0.96f, 0.92f), 1.5f);
    }
}

SofaVisualProxyRoute EditorFrameGraph::sofaVisualProxyRoute(core::BaseConnectable* real) const {
    auto it = m_sofaVisualProxyRoutes.find(real);
    return it == m_sofaVisualProxyRoutes.end() ? SofaVisualProxyRoute{} : it->second;
}

SofaResolvedLinkRoute EditorFrameGraph::resolveSofaLinkRoute(const FrameLink& link) const {
    SofaResolvedLinkRoute resolved;
    resolved.visibleInput = link.input ? link.input->ownerNode : nullptr;
    resolved.visibleOutput = link.output ? link.output->ownerNode : nullptr;
    if (!link.gui) return resolved;
    BaseSocket* input = link.gui->getInputSocket();
    BaseSocket* output = link.gui->getOutputSocket();
    if (!input || !output) return resolved;

    // The real->proxy internal bridge must never be routed back onto its
    // own external proxy socket (that would create a zero-length self-link).
    const auto internal = [](BaseSocket* socket) {
        auto* pin = dynamic_cast<BaseExternalNodePin*>(socket->get_pin());
        return pin && socket == pin->getInternalSocket();
    };
    if (internal(input) || internal(output)) return resolved;

    const auto route = [&](BaseSocket* socket) {
        if (!socket) return SofaVisualProxyRoute{};
        if (auto* external = dynamic_cast<BaseExternalNodePin*>(socket->get_pin())) {
            // A persistent link may terminate directly on the exported pin,
            // not on its underlying SOFA data. The previous implementation
            // deliberately skipped all BaseExternalNodePin endpoints, so the
            // preview policy suppressed these links on folded SofaNodes.
            auto found = m_sofaProxyVisualOwners.find(external);
            if (found == m_sofaProxyVisualOwners.end()) return SofaVisualProxyRoute{};
            // The logical link may terminate on an ancestor proxy which is no
            // longer drawn. Return the socket of the single displayed proxy,
            // not the socket passed by the persistent logical connection.
            return found->second;
        }
        return sofaVisualProxyRoute(socket->getConnectable());
    };
    resolved.input = route(input);
    resolved.output = route(output);
    if (resolved.input.visibleNode) resolved.visibleInput = resolved.input.visibleNode;
    if (resolved.output.visibleNode) resolved.visibleOutput = resolved.output.visibleNode;
    // Some exported peers are the opened frame itself and consequently have
    // no separate rendered FrameNode. They are still outside a folded child.
    const auto outside = [](const FrameNode* host, const FrameNode* peer) {
        return host && (!peer || !insideOpenedFrame(host, peer));
    };
    resolved.crossesSofaProxyBoundary =
        outside(resolved.input.visibleNode, resolved.visibleOutput) ||
        outside(resolved.output.visibleNode, resolved.visibleInput);
    return resolved;
}

FramePin* EditorFrameGraph::addPin(core::InternalDataOwner* owner, FrameNode* node, GraphDomain domain, bool direct) {
    // Owners and GUIs are both indexed because proxies can make different
    // model paths resolve to the same persistent pin GUI.
    if (!owner)
        return nullptr;
    auto attach = [node, owner, domain, direct](FramePin* pin) {
        if (!node || !pin) return pin;
        if (std::find(node->pins.begin(), node->pins.end(), pin) == node->pins.end())
            node->pins.push_back(pin);
        if (direct && std::find(node->directPins.begin(), node->directPins.end(), pin) == node->directPins.end())
            node->directPins.push_back(pin);
        if (direct && !pin->ownerNode) pin->ownerNode = node;
        node->domain |= domain;
        if (isInternalDataSignalSource(owner) && ownerHasVisibleInternalSignal(owner))
            node->domain |= GraphDomain::Task;
        return pin;
    };
    if (auto found = m_pinRecordIndex.find(owner); found != m_pinRecordIndex.end())
        return attach(found->second);

    NodePinGui* gui = NodeEditor::toPinGui(owner);
    if (!gui)
        return nullptr;
    if (auto found = m_pinGuiIndex.find(gui); found != m_pinGuiIndex.end())
        return attach(found->second);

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
    if (node && direct) {
        node->directPins.push_back(result);
        result->ownerNode = node;
    }
    if (node) {
        node->domain |= domain;
        if (isInternalDataSignalSource(owner)) node->domain |= GraphDomain::Task;
    }
    return result;
}

std::pair<bool, double> EditorFrameGraph::connectionOrderY(FramePin* pin) const {
    if (!pin || !pin->gui) return {false, 0.0};
    const auto projectionIndex = static_cast<std::size_t>(NodeEditor::getActiveProjection());
    const auto& pinPosition = m_previousPinPosition[projectionIndex];
    const auto& remotePosition = m_previousRemotePinPosition[projectionIndex];
    const auto& remoteByConnectable = m_previousRemoteConnectablePosition[projectionIndex];
    const auto& departureY = m_previousDepartureY[projectionIndex];
    const auto& departureByConnectable = m_previousDepartureConnectableY[projectionIndex];

    std::vector<BaseSocket*> sockets;
    auto addSocket = [&sockets](BaseSocket* socket) {
        if (!socket) return;
        if (std::find(sockets.begin(), sockets.end(), socket) == sockets.end()) sockets.push_back(socket);
    };
    // An exported row has two short bridge sockets.  Its *external* side is the
    // one that represents the cable visible outside the context; using the
    // internal side would make the row chase its own child pin.
    if (pin->externalGui) {
        addSocket(pin->externalGui->getExternalSocket());
    } else {
        for (BaseSocket* socket : pin->gui->input_sockets()) addSocket(socket);
        for (BaseSocket* socket : pin->gui->output_sockets()) addSocket(socket);
        addSocket(pin->inputSocket);
        addSocket(pin->outputSocket);
    }

    ImVec2 ownSum{}; std::size_t ownCount = 0;
    ImVec2 remoteSum{}; std::size_t remoteCount = 0;
    double departureSum = 0.0; std::size_t departureCount = 0;
    std::unordered_set<const core::BaseConnectable*> connectables;
    for (BaseSocket* socket : sockets) {
        if (!socket) continue;
        if (socket->getId()) {
            if (auto it = pinPosition.find(socket->getId().Get()); it != pinPosition.end()) {
                ownSum.x += it->second.x; ownSum.y += it->second.y; ++ownCount;
            }
            if (auto it = remotePosition.find(socket->getId().Get()); it != remotePosition.end()) {
                remoteSum.x += it->second.x; remoteSum.y += it->second.y; ++remoteCount;
            }
            if (auto it = departureY.find(socket->getId().Get()); it != departureY.end()) {
                departureSum += it->second; ++departureCount;
            }
        }
        if (auto* connectable = socket->getConnectable()) connectables.insert(connectable);
    }
    // Proxy sockets and the real data socket expose the same BaseConnectable.
    // Use semantic aliases when the exact visible socket ID has no route.
    if (!departureCount) {
        for (const auto* connectable : connectables) {
            if (auto it = departureByConnectable.find(connectable); it != departureByConnectable.end()) {
                departureSum += it->second; ++departureCount;
            }
        }
    }
    if (departureCount) return {true, departureSum / static_cast<double>(departureCount)};
    if (!remoteCount) {
        for (const auto* connectable : connectables) {
            if (auto it = remoteByConnectable.find(connectable); it != remoteByConnectable.end()) {
                remoteSum.x += it->second.x; remoteSum.y += it->second.y; ++remoteCount;
            }
        }
    }
    if (!ownCount && !remoteCount) return {false, 0.0};
    if (!remoteCount) return {true, ownSum.y / static_cast<double>(ownCount)};
    const ImVec2 remote{remoteSum.x / static_cast<float>(remoteCount),
                        remoteSum.y / static_cast<float>(remoteCount)};
    if (!ownCount) return {true, remote.y};
    const ImVec2 own{ownSum.x / static_cast<float>(ownCount),
                     ownSum.y / static_cast<float>(ownCount)};
    return {true, geometry::connectionLookaheadY(own.x, own.y, remote.x, remote.y)};
}

std::pair<bool, double> EditorFrameGraph::renderedPinY(FramePin* pin) const {
    if (!pin || !pin->gui) return {false, 0.0};
    const auto projectionIndex = static_cast<std::size_t>(NodeEditor::getActiveProjection());
    const auto& previousPinPosition = m_previousPinPosition[projectionIndex];

    std::unordered_set<std::uintptr_t> ids;
    auto add = [&ids](BaseSocket* socket) {
        if (socket && socket->getId()) ids.insert(socket->getId().Get());
    };
    if (pin->externalGui) {
        add(pin->externalGui->getExternalSocket());
    } else {
        for (BaseSocket* socket : pin->gui->input_sockets()) add(socket);
        for (BaseSocket* socket : pin->gui->output_sockets()) add(socket);
        add(pin->inputSocket);
        add(pin->outputSocket);
    }

    double sum = 0.0;
    std::size_t count = 0;
    for (std::uintptr_t id : ids) {
        auto it = previousPinPosition.find(id);
        if (it == previousPinPosition.end()) continue;
        sum += it->second.y;
        ++count;
    }
    return count ? std::pair<bool, double>{true, sum / static_cast<double>(count)}
                 : std::pair<bool, double>{false, 0.0};
}

std::pair<bool, double> EditorFrameGraph::connectionOrderY(BaseSocket* socket) const {
    if (!socket) return {false, 0.0};
    const auto projectionIndex = static_cast<std::size_t>(NodeEditor::getActiveProjection());
    const auto& pinPosition = m_previousPinPosition[projectionIndex];
    const auto& remotePosition = m_previousRemotePinPosition[projectionIndex];
    const auto& remoteByConnectable = m_previousRemoteConnectablePosition[projectionIndex];
    const auto& departureY = m_previousDepartureY[projectionIndex];
    const auto& departureByConnectable = m_previousDepartureConnectableY[projectionIndex];

    ImVec2 own{}; bool hasOwn = false;
    if (socket->getId()) {
        if (auto it = pinPosition.find(socket->getId().Get()); it != pinPosition.end()) {
            own = it->second; hasOwn = true;
        }
    }

    if (socket->getId()) {
        if (auto it = departureY.find(socket->getId().Get()); it != departureY.end())
            return {true, it->second};
    }
    if (auto* connectable = socket->getConnectable()) {
        if (auto it = departureByConnectable.find(connectable); it != departureByConnectable.end())
            return {true, it->second};
    }

    ImVec2 remote{}; bool hasRemote = false;
    if (socket->getId()) {
        if (auto it = remotePosition.find(socket->getId().Get()); it != remotePosition.end()) {
            remote = it->second; hasRemote = true;
        }
    }
    if (!hasRemote) {
        if (auto* connectable = socket->getConnectable()) {
            if (auto it = remoteByConnectable.find(connectable); it != remoteByConnectable.end()) {
                remote = it->second; hasRemote = true;
            }
        }
    }
    if (hasOwn && hasRemote)
        return {true, geometry::connectionLookaheadY(own.x, own.y, remote.x, remote.y)};
    if (hasRemote) return {true, remote.y};
    if (hasOwn) return {true, own.y};
    return {false, 0.0};
}

std::pair<bool, double> EditorFrameGraph::renderedPinY(BaseSocket* socket) const {
    if (!socket || !socket->getId()) return {false, 0.0};
    const auto projectionIndex = static_cast<std::size_t>(NodeEditor::getActiveProjection());
    const auto& pinPosition = m_previousPinPosition[projectionIndex];
    auto it = pinPosition.find(socket->getId().Get());
    return it == pinPosition.end() ? std::pair<bool, double>{false, 0.0}
                                   : std::pair<bool, double>{true, it->second.y};
}

void EditorFrameGraph::captureRenderedPinGeometry() {
    const auto projectionIndex = static_cast<std::size_t>(NodeEditor::getActiveProjection());

    // Build fresh maps and publish them only when complete.  In addition to the
    // exact socket ID, keep an ID->socket table so proxy sockets can be related
    // back to the child BaseConnectable they expose.
    std::unordered_map<std::uintptr_t, ImVec2> pinPosition;
    std::unordered_map<std::uintptr_t, BaseSocket*> socketById;
    auto capturePin = [&pinPosition](ed::PinId id) {
        if (!id) return;
        ImVec2 pivot{};
        if (ed::GetPinPivot(id, &pivot)) pinPosition[id.Get()] = pivot;
    };
    auto captureSocket = [&capturePin, &socketById](BaseSocket* socket) {
        if (!socket || !socket->getId()) return;
        socketById[socket->getId().Get()] = socket;
        capturePin(socket->getId());
    };

    for (FramePin& pin : m_pinStorage) {
        if (pin.gui) {
            for (BaseSocket* socket : pin.gui->input_sockets()) captureSocket(socket);
            for (BaseSocket* socket : pin.gui->output_sockets()) captureSocket(socket);
        }
        captureSocket(pin.inputSocket);
        captureSocket(pin.outputSocket);
        if (pin.externalGui) {
            captureSocket(pin.externalGui->getInternalSocket());
            captureSocket(pin.externalGui->getExternalSocket());
        }
    }

    // Retain optional external socket capture for other presentation plugins.
    // Folded SOFA roots now draw only proxy rows and no longer populate these
    // legacy externalInputs/externalOutputs lists.
    std::unordered_set<const FrameNode*> visitedNodes;
    std::function<void(const FrameNode*)> captureExternalSockets = [&](const FrameNode* node) {
        if (!node || !visitedNodes.insert(node).second) return;
        for (BaseSocket* socket : node->externalInputs) captureSocket(socket);
        for (BaseSocket* socket : node->externalOutputs) captureSocket(socket);
        for (const FrameNode* child : node->children) captureExternalSockets(child);
    };
    for (const FrameNode* root : m_roots) captureExternalSockets(root);
    captureExternalSockets(m_contextNode);

    struct Accum {
        double x = 0.0, y = 0.0;
        std::size_t count = 0;
        void add(const ImVec2& p) { x += p.x; y += p.y; ++count; }
        ImVec2 average() const { return count ? ImVec2(static_cast<float>(x/count), static_cast<float>(y/count)) : ImVec2{}; }
    };
    std::unordered_map<std::uintptr_t, Accum> remoteAccum;
    std::unordered_map<const core::BaseConnectable*, Accum> connectableRemoteAccum;
    struct ScalarAccum { double sum = 0.0; std::size_t count = 0; void add(double v){ sum += v; ++count; } };
    std::unordered_map<std::uintptr_t, ScalarAccum> departureAccum;
    std::unordered_map<const core::BaseConnectable*, ScalarAccum> connectableDepartureAccum;

    auto captureLink = [&](ed::LinkId linkId) {
        if (!linkId) return;
        ImVec2 liveA{}, liveB{};
        if (!ed::GetLinkEndpoints(linkId, &liveA, &liveB)) return;
        ed::PinId a{}, b{};
        if (!ed::GetLinkPins(linkId, &a, &b) || !a || !b) return;
        ImVec2 pa{}, pb{};
        if (!ed::GetPinPivot(a, &pa) || !ed::GetPinPivot(b, &pb)) return;
        pinPosition[a.Get()] = pa;
        pinPosition[b.Get()] = pb;

        BaseSocket* sa = nullptr;
        BaseSocket* sb = nullptr;
        if (auto it = socketById.find(a.Get()); it != socketById.end()) sa = it->second;
        if (auto it = socketById.find(b.Get()); it != socketById.end()) sb = it->second;
        core::BaseConnectable* ca = sa ? sa->getConnectable() : nullptr;
        core::BaseConnectable* cb = sb ? sb->getConnectable() : nullptr;

        // The tiny child<->proxy bridge has the same semantic connectable at
        // both ends.  It must never be interpreted as the remote cable target.
        // Unknown/synthetic sockets are still semantic because there is no proxy
        // identity available to classify them otherwise.
        const bool semantic = !ca || !cb || ca != cb;
        if (!semantic) return;

        remoteAccum[a.Get()].add(pb);
        remoteAccum[b.Get()].add(pa);
        ImVec2 departureA{}, departureB{};
        const bool haveDeparture = ed::GetLinkOrderProbes(linkId, &departureA, &departureB);
        if (haveDeparture) {
            departureAccum[a.Get()].add(departureA.y);
            departureAccum[b.Get()].add(departureB.y);
        }
        if (ca && cb && ca != cb) {
            connectableRemoteAccum[ca].add(pb);
            connectableRemoteAccum[cb].add(pa);
            if (haveDeparture) {
                connectableDepartureAccum[ca].add(departureA.y);
                connectableDepartureAccum[cb].add(departureB.y);
            }
        }
    };

    for (LinkGui* link : m_links)
        if (link) captureLink(link->getId());
    for (const FrameSignalLink& link : m_signalLinkStorage)
        captureLink(link.id);

    std::unordered_map<std::uintptr_t, ImVec2> remotePosition;
    remotePosition.reserve(remoteAccum.size());
    for (const auto& [id, acc] : remoteAccum)
        if (acc.count) remotePosition[id] = acc.average();

    std::unordered_map<const core::BaseConnectable*, ImVec2> remoteByConnectable;
    remoteByConnectable.reserve(connectableRemoteAccum.size());
    for (const auto& [connectable, acc] : connectableRemoteAccum)
        if (connectable && acc.count) remoteByConnectable[connectable] = acc.average();

    std::unordered_map<std::uintptr_t, double> departureY;
    departureY.reserve(departureAccum.size());
    for (const auto& [id, acc] : departureAccum)
        if (acc.count) departureY[id] = acc.sum / static_cast<double>(acc.count);
    std::unordered_map<const core::BaseConnectable*, double> departureByConnectable;
    departureByConnectable.reserve(connectableDepartureAccum.size());
    for (const auto& [connectable, acc] : connectableDepartureAccum)
        if (connectable && acc.count) departureByConnectable[connectable] = acc.sum / static_cast<double>(acc.count);

    m_previousPinPosition[projectionIndex] = std::move(pinPosition);
    m_previousRemotePinPosition[projectionIndex] = std::move(remotePosition);
    m_previousRemoteConnectablePosition[projectionIndex] = std::move(remoteByConnectable);
    m_previousDepartureY[projectionIndex] = std::move(departureY);
    m_previousDepartureConnectableY[projectionIndex] = std::move(departureByConnectable);
    // Mark only this projection ready: Data and Signal views have independent
    // persistent node layouts and may be built/drawn at different times.
    m_nodePositionGeometryRevision[projectionIndex] =
        m_nodePositionRevision[projectionIndex];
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
    // Preserve the opened SOFA context's own direct connections without
    // drawing its node/frame as a separate root.
    if (m_focusedFrame) {
        for (FramePin* pin : m_focusedFrame->directPins) pin->collectLinks(m_links);
        for (FramePin* pin : m_focusedFrame->contextInputs) pin->collectLinks(m_links);
        for (FramePin* pin : m_focusedFrame->contextOutputs) pin->collectLinks(m_links);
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

// Synthetic TaskFlow signal links are not FrameLink objects and need the
// same internal/external visibility test. Walk the model LCA but consult
// transient FrameNodes: saved layouts and off-canvas ancestor groups must
// not override the current presentation.
bool syntheticLinkAllowed(core::ContainerContext* source,
                          core::ContainerContext* target) {
    if (!source || !target) return true;
    auto* common = core::RootContext::findLCA(source, target);
    for (auto* context = common; context; context = context->getParent()) {
        auto* group = dynamic_cast<core::BaseNodeContext*>(context);
        auto* node = group ? dynamic_cast<core::BaseNode*>(group) : nullptr;
        auto* frame = node ? NodeEditor::findResolvedNode(node) : nullptr;
        if (!frame) continue;
        if (frame->forceChildren) break;
        if (!showContainerInternalLinks(frame->layout,
                frame->expanded && frame->childrenVisible(NodeEditor::getActiveProjection())))
            return false;
    }
    return true;
}

core::ContainerContext* syntheticSignalSourceContext(core::InternalDataOwner* owner) {
    auto* connectable = dynamic_cast<core::BaseConnectable*>(signalSourceOwner(owner));
    if (!connectable) return nullptr;
    auto* parent = connectable->getConnectableOwner();
    return parent ? parent->getContainerContext() : nullptr;
}

void EditorFrameGraph::collectInternalSignalLinks() {
    m_signalLinkStorage.clear();
    std::unordered_set<core::BaseInternalSignal*> seenSignals;

    std::unordered_set<FramePin*> sourcePins;
    for (FrameNode& node : m_nodeStorage)
        for (FramePin* pin : node.resolvedSignalPins())
            if (pin) sourcePins.insert(pin);

    for (FramePin* pin : sourcePins) {
        if (!pin || !pin->model || !isInternalDataSignalSource(pin->model)) continue;
        auto* container = signalContainerFor(pin->model);
        if (!container) continue;
        auto* sourceContext = syntheticSignalSourceContext(pin->model);

        for (auto* signal : container->getSignals()) {
            if (!signal || !seenSignals.insert(signal).second) continue;

            for (auto* input : signal->getInstalledInputs()) {
                if (!input) continue;
                auto* task = input->getTask();
                if (!syntheticLinkAllowed(sourceContext,
                        task ? task->getContainerContext() : nullptr))
                    continue;
                ed::PinId target(input);
                if (auto* connectable = dynamic_cast<core::TaskInput_BaseConnectable*>(input)) {
                    auto found = m_pinRecordIndex.find(connectable);
                    if (found != m_pinRecordIndex.end() && found->second && found->second->inputSocket)
                        target = found->second->inputSocket->getId();
                }
                m_signalLinkStorage.emplace_back();
                FrameSignalLink& link = m_signalLinkStorage.back();
                link.signal = signal;
                link.listener = input;
                link.target = target;
                link.id = ed::LinkId(&link);
            }

            for (auto* requirement : signal->getInstalledRequirements()) {
                if (!requirement) continue;
                auto* task = requirement->getTask();
                if (!syntheticLinkAllowed(sourceContext,
                        task ? task->getContainerContext() : nullptr))
                    continue;
                m_signalLinkStorage.emplace_back();
                FrameSignalLink& link = m_signalLinkStorage.back();
                link.signal = signal;
                link.listener = requirement;
                link.target = ed::PinId(requirement);
                link.id = ed::LinkId(&link);
            }
        }
    }
}

void EditorFrameGraph::drawInternalSignalLinks(BaseNodeViewer* view) const {
    if (!view || NodeEditor::getActiveProjection() != GraphProjection::TaskFlow) return;
    for (const FrameSignalLink& link : m_signalLinkStorage) {
        if (!link.signal || !link.target || !link.id) continue;
        if (!view->registerLinkId(link.id)) continue;
        ed::Link(link.id, ed::PinId(link.signal), link.target,
                 ImVec4(0.82f, 0.82f, 0.82f, 0.92f), 1.5f);
    }
}

bool EditorFrameGraph::isSyntheticSignalPin(ed::PinId id) const {
    if (!id) return false;

    // A source signal can legitimately have no listener yet, so it may have
    // no FrameSignalLink.  Scan the signal owners as well as dependency edges
    // before NodeView is allowed to reinterpret a PinId as BaseSocket*.
    std::unordered_set<core::SignalContainer*> seen;
    std::unordered_set<FramePin*> sourcePins;
    for (const FrameNode& node : m_nodeStorage)
        for (FramePin* pin : node.resolvedSignalPins())
            if (pin) sourcePins.insert(pin);
    for (FramePin* pin : sourcePins) {
        if (!pin || !pin->model || !isInternalDataSignalSource(pin->model)) continue;
        auto* container = signalContainerFor(pin->model);
        if (!container || !seen.insert(container).second) continue;
        for (auto* signal : container->getSignals())
            if (signalVisibleInProjection(signal) && id == ed::PinId(signal)) return true;
    }

    // Generic task-policy/requirement pins are synthetic too even when they
    // are currently not installed on any signal (hence no dependency edge).
    for (const FramePin& pin : m_pinStorage) {
        if (!pin.task) continue;
        for (auto* input : pin.task->get_inputs()) {
            if (!input || dynamic_cast<core::TaskInput_BaseConnectable*>(input)) continue;
            if (id == ed::PinId(input)) return true;
        }
        for (auto* requirement : pin.task->get_requirements())
            if (requirement && id == ed::PinId(requirement)) return true;
    }

    for (const FrameSignalLink& link : m_signalLinkStorage)
        if (link.listener && id == ed::PinId(link.listener)) return true;
    return false;
}

bool EditorFrameGraph::isSyntheticSignalLink(ed::LinkId id) const {
    if (!id) return false;
    for (const FrameSignalLink& link : m_signalLinkStorage)
        if (link.id == id) return true;
    return false;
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

FrameNode* EditorFrameGraph::findNode(BaseNodeGui* gui) const {
    auto found = m_nodeGuiIndex.find(gui);
    return found == m_nodeGuiIndex.end() ? nullptr : found->second;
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
