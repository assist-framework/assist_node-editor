#include <assist/visual/gui/SchedulerTaskView.h>

#include <cmath>
#include <cstdio>
#include <functional>

#include <assist/visual/custom_gui/CustomGUIFactory.h>

namespace assist::visual {

namespace {

bool captureConfigMatches(const SchedulerTaskView::Timer::CaptureConfig& config,
                          const std::string& scheduler,
                          const std::string& runLabel) {
    using Timer = SchedulerTaskView::Timer;
    return config.enabled && config.scope == Timer::CaptureScope::TimerSubtree
        && config.scope_timer == scheduler
        && config.window == Timer::WindowMode::TriggerCalls
        && config.trigger_timer == scheduler && config.trigger_calls == 1
        && config.keep_timeline && config.run_label == runLabel;
}

} // namespace

NodeView* SchedulerTaskView::resolveTarget(std::vector<NodeView*>* all) {
    auto* root = core::RootContext::getRootContext();
    if (!root) { m_target = nullptr; return nullptr; }
    auto* container = root->internalData().get_or_create<CustomGuiContainer>();
    std::vector<NodeView*> views;
    for (const auto& gui : container->getCustomGui())
        if (auto* nodeView = dynamic_cast<NodeView*>(gui.get())) views.push_back(nodeView);
    if (all) *all = views;

    const bool targetAlive = m_target &&
        std::find(views.begin(), views.end(), m_target) != views.end();
    if (!targetAlive) m_target = nullptr;
    if (!m_target && !m_targetName.empty())
        for (NodeView* view : views)
            if (view->d_name.getValue() == m_targetName) { m_target = view; break; }
    if (!m_target && views.size() == 1) m_target = views.front();
    if (m_target) m_targetName = m_target->d_name.getValue();
    return m_target;
}

void SchedulerTaskView::drawAssociation() {
    std::vector<NodeView*> views;
    resolveTarget(&views);

    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Node editor");
    ImGui::SameLine();
    const std::string preview = m_target ? m_target->d_name.getValue() : "No Node View found";
    ImGui::SetNextItemWidth(std::min(360.0f, ImGui::GetContentRegionAvail().x));
    if (ImGui::BeginCombo("##associatedNodeView", preview.c_str())) {
        for (NodeView* view : views) {
            const bool selected = view == m_target;
            if (ImGui::Selectable(view->d_name.getValue().c_str(), selected) && !selected) {
                stopCaptureSession();
                m_target = view;
                m_targetName = view->d_name.getValue();
                m_schedulerName.clear();
                m_heldSnapshot.reset();
                chooseDefaultScheduler();
            }
            if (selected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
}

void SchedulerTaskView::drawNodeControls() {
    if (!m_target) return;
    ImGui::SameLine();
    ImGui::TextDisabled("| View");
    ImGui::SameLine();
    const auto current = m_target->externalViewMode();
    const auto button = [&](const char* label, NodeView::ExternalViewMode mode) {
        if (current == mode) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
        const bool clicked = ImGui::SmallButton(label);
        if (current == mode) ImGui::PopStyleColor();
        if (clicked) m_target->setExternalViewMode(mode);
        ImGui::SameLine();
    };
    button("Mixed", NodeView::ExternalViewMode::Mixed);
    button("Data", NodeView::ExternalViewMode::Data);
    button("Signals", NodeView::ExternalViewMode::Signals);
    button("Split", NodeView::ExternalViewMode::Split);
    if (ImGui::SmallButton("Fit")) m_target->fitAll();
    ImGui::SameLine();
    bool external = m_target->get_show_external();
    if (ImGui::Checkbox("External pins", &external)) m_target->set_show_external(external);
}

std::vector<std::pair<const void*, std::string>> SchedulerTaskView::schedulerChoices() const {
    std::vector<std::pair<const void*, std::string>> result;
    for (const auto& [key, data] : core::helper::Scheduler::getData())
        if (!data.m_name.empty() && data.m_desiredEllapsedTime > 0.0)
            result.emplace_back(key, data.m_name);
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) return a.second < b.second;
        return std::less<const void*>{}(a.first, b.first);
    });
    return result;
}

void SchedulerTaskView::chooseDefaultScheduler() {
    if (!m_target || !m_schedulerName.empty()) return;
    const auto choices = schedulerChoices();
    const void* targetWindow = reinterpret_cast<const void*>(m_target->getWindowId());
    for (const auto& [key, name] : choices)
        if (key == targetWindow) { m_schedulerName = name; return; }
    if (!choices.empty()) m_schedulerName = choices.front().second;
}

void SchedulerTaskView::selectScheduler(const std::string& name) {
    if (name == m_schedulerName) return;
    stopCaptureSession();
    m_schedulerName = name;
    m_heldSnapshot.reset();
    m_selectedCaptureIndex = 0;
    m_followLatest = true;
}

void SchedulerTaskView::drawCaptureControls() {
    chooseDefaultScheduler();
    const auto choices = schedulerChoices();

    ImGui::Separator();
    ImGui::Checkbox("Capture", &m_captureEnabled);
    ImGui::SameLine();
    if (ImGui::Checkbox("Pause", &m_paused) && m_paused) {
        const FrameCapture held = currentCapture();
        m_heldSnapshot = held.snapshot;
        m_heldThread = held.thread;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Clear")) restartOwnedCapture();
    ImGui::SameLine();
    ImGui::TextDisabled("Complete frame");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(std::min(360.0f, ImGui::GetContentRegionAvail().x));
    if (ImGui::BeginCombo("##schedulerFrame", m_schedulerName.empty() ? "No timed scheduler" : m_schedulerName.c_str())) {
        for (const auto& [key, name] : choices) {
            (void)key;
            const bool selected = name == m_schedulerName;
            if (ImGui::Selectable(name.c_str(), selected)) selectScheduler(name);
            if (selected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    syncCaptureSession();
}

void SchedulerTaskView::startCaptureSession() {
    if (m_sessionActive || m_schedulerName.empty()) return;
    if (s_activeViews++ == 0) {
        s_timerWasActive = Timer::isActivatedTimer();
        if (!s_timerWasActive) Timer::activateTimer();
    }
    m_sessionActive = true;
    m_runLabel = "SchedulerTaskView/" + std::to_string(reinterpret_cast<std::uintptr_t>(this))
               + "/" + std::to_string(++m_generation);
    configureNewThreads();
}

void SchedulerTaskView::configureNewThreads() {
    if (!m_sessionActive) return;
    for (const auto& thread : Timer::getThreadInfos()) {
        if (m_configuredThreads.count(thread.id)) continue;
        m_savedThreads.emplace(thread.id, SavedThreadState{thread.config,
                                                           thread.status.recording_enabled});
        if (!thread.status.recording_enabled)
            Timer::setThreadCaptureEnabled(thread.id, true);
        Timer::CaptureConfig config;
        config.enabled = true;
        config.scope = Timer::CaptureScope::TimerSubtree;
        config.scope_timer = m_schedulerName;
        config.window = Timer::WindowMode::TriggerCalls;
        config.trigger_timer = m_schedulerName;
        config.trigger_calls = 1;
        config.history_capacity = 120;
        config.keep_timeline = true;
        config.max_timeline_records = 200000;
        config.max_recording_depth = -1;
        config.run_label = m_runLabel;
        Timer::configureCapture(thread.id, config, true);
        m_configuredThreads.insert(thread.id);
    }
}

void SchedulerTaskView::stopCaptureSession() {
    if (!m_sessionActive) return;
    for (const auto& [thread, state] : m_savedThreads) {
        Timer::configureCapture(thread, state.config, true);
        if (!state.recordingEnabled) Timer::setThreadCaptureEnabled(thread, false);
    }
    m_savedThreads.clear();
    m_configuredThreads.clear();
    m_sessionActive = false;
    if (s_activeViews && --s_activeViews == 0 && !s_timerWasActive)
        Timer::desactivateTimer();
}

void SchedulerTaskView::syncCaptureSession() {
    const bool shouldCapture = m_displayed && m_target && m_captureEnabled
                            && !m_paused && !m_schedulerName.empty();
    if (!shouldCapture) stopCaptureSession();
    else {
        startCaptureSession();
        configureNewThreads();
    }
}

void SchedulerTaskView::restartOwnedCapture() {
    m_heldSnapshot.reset();
    m_selectedCaptureIndex = 0;
    m_followLatest = true;
    const bool restart = m_sessionActive;
    stopCaptureSession();
    if (restart) startCaptureSession();
}

std::vector<SchedulerTaskView::FrameCapture> SchedulerTaskView::captures() const {
    std::vector<FrameCapture> result;
    if (m_runLabel.empty()) return result;
    for (const auto& thread : Timer::getThreadInfos()) {
        for (const auto& snapshot : Timer::getSnapshotHistory(thread.id)) {
            if (!snapshot || !captureConfigMatches(snapshot->capture.config, m_schedulerName, m_runLabel)) continue;
            result.push_back({snapshot, thread.name});
        }
    }
    std::sort(result.begin(), result.end(), [](const FrameCapture& a, const FrameCapture& b) {
        if (a.snapshot->capture.created_at != b.snapshot->capture.created_at)
            return a.snapshot->capture.created_at > b.snapshot->capture.created_at;
        return a.snapshot->capture.index > b.snapshot->capture.index;
    });
    return result;
}

SchedulerTaskView::FrameCapture SchedulerTaskView::currentCapture() {
    if ((m_paused || !m_captureEnabled) && m_heldSnapshot)
        return {m_heldSnapshot, m_heldThread};
    const auto frames = captures();
    if (frames.empty()) return {};
    if (m_followLatest) {
        m_selectedCaptureIndex = frames.front().snapshot->capture.index;
        return frames.front();
    }
    for (const auto& frame : frames)
        if (frame.snapshot->capture.index == m_selectedCaptureIndex) return frame;
    m_followLatest = true;
    m_selectedCaptureIndex = frames.front().snapshot->capture.index;
    return frames.front();
}

std::string SchedulerTaskView::lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

SchedulerTaskView::EventKind SchedulerTaskView::classify(const Timer::TimelineRecord& event) {
    const std::string text = lower(event.label + " " + event.path);
    const bool device = text.find("gpu") != std::string::npos || text.find("cuda") != std::string::npos
                     || text.find("cpu") != std::string::npos || text.find("host") != std::string::npos
                     || text.find("device") != std::string::npos;
    const bool movement = text.find("copy") != std::string::npos || text.find("transfer") != std::string::npos
                       || text.find("upload") != std::string::npos || text.find("download") != std::string::npos
                       || text.find("gather") != std::string::npos || text.find("scatter") != std::string::npos
                       || text.find("h2d") != std::string::npos || text.find("d2h") != std::string::npos;
    // Copy counters are usually ValSet samples (count/bytes) while timed copy
    // scopes carry the device direction in their label. Keep both families in
    // the same orange category, and leave unrelated ValSet diagnostics purple.
    if (movement && (device || event.kind == Timer::TimelineRecord::Kind::Value))
        return EventKind::Transfer;
    if (event.kind == Timer::TimelineRecord::Kind::Value) return EventKind::Value;
    if (event.task) return EventKind::Task;
    return EventKind::Step;
}

const char* SchedulerTaskView::kindName(EventKind kind) {
    switch (kind) {
    case EventKind::Task: return "Task";
    case EventKind::Transfer: return "CPU/GPU";
    case EventKind::Value: return "ValSet";
    case EventKind::Step: return "Step";
    }
    return "Step";
}

ImVec4 SchedulerTaskView::kindColor(EventKind kind) {
    switch (kind) {
    case EventKind::Task: return ImVec4(0.35f, 0.68f, 1.00f, 1.0f);
    case EventKind::Transfer: return ImVec4(1.00f, 0.58f, 0.18f, 1.0f);
    case EventKind::Value: return ImVec4(0.78f, 0.43f, 1.00f, 1.0f);
    case EventKind::Step: return ImVec4(0.50f, 0.82f, 0.58f, 1.0f);
    }
    return ImVec4(1, 1, 1, 1);
}

ImVec4 SchedulerTaskView::heatColor(double percent) {
    const float t = static_cast<float>(std::clamp(percent / 25.0, 0.0, 1.0));
    return ImVec4(0.20f + 0.75f * t, 0.72f - 0.50f * t, 0.18f, 0.95f);
}

ImU32 SchedulerTaskView::rowColor(EventKind kind, double percent) {
    const ImVec4 base = kindColor(kind);
    const ImVec4 heat = heatColor(percent);
    const float blend = static_cast<float>(std::clamp(percent / 50.0, 0.0, 0.45));
    return ImGui::ColorConvertFloat4ToU32(ImVec4(
        base.x * (1.0f - blend) + heat.x * blend,
        base.y * (1.0f - blend) + heat.y * blend,
        base.z * (1.0f - blend) + heat.z * blend, 0.13f + blend * 0.18f));
}

std::unordered_map<const core::BaseLocalTask*, SchedulerTaskView::OwnerInfo>
SchedulerTaskView::taskOwners() {
    std::unordered_map<const core::BaseLocalTask*, OwnerInfo> result;
    std::function<void(core::ContainerContext*, const std::string&)> visit =
        [&](core::ContainerContext* context, const std::string& prefix) {
            if (!context) return;
            for (auto* node : context->getNodes()) {
                if (!node) continue;
                const std::string path = prefix.empty() ? std::string(node->getName())
                                                       : prefix + "/" + node->getName();
                if (auto* tasks = dynamic_cast<core::TaskContainer*>(node))
                    for (auto* task : tasks->getTasks()) result[task] = {node, path};
                if (auto* nested = dynamic_cast<core::ContainerContext*>(node)) visit(nested, path);
            }
        };
    visit(core::RootContext::getRootContext(), {});
    return result;
}

void SchedulerTaskView::drawFrame(const FrameCapture& frame) {
    if (!frame.snapshot) {
        ImGui::Spacing();
        ImGui::TextDisabled(m_sessionActive ? "Waiting for the next complete scheduler frame..."
                                            : "Capture is inactive.");
        return;
    }

    const auto& snapshot = *frame.snapshot;
    const double frameMs = snapshot.capture.scope_ms > 0.0
                         ? snapshot.capture.scope_ms : snapshot.capture.wall_ms;
    ImGui::SeparatorText("Captured scheduler frame");
    ImGui::Text("%s  |  frame #%llu  |  %.3f ms  |  %zu events",
                frame.thread.empty() ? "thread" : frame.thread.c_str(),
                static_cast<unsigned long long>(snapshot.capture.index), frameMs,
                snapshot.timeline.size());
    if (snapshot.capture.timeline_truncated) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.2f, 1.0f), "Timeline truncated");
    }

    const auto owners = taskOwners();
    std::unordered_map<std::uint64_t, const Timer::TimelineRecord*> byId;
    for (const auto& event : snapshot.timeline) byId[event.event_id] = &event;

    const ImGuiTableFlags flags = ImGuiTableFlags_Resizable | ImGuiTableFlags_Reorderable
        | ImGuiTableFlags_Hideable | ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg
        | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp;
    if (!ImGui::BeginTable("##schedulerTimeline", 9, flags, ImVec2(0, 0))) return;
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, 42.0f);
    ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn("Task / node path", ImGuiTableColumnFlags_WidthStretch, 1.25f);
    ImGui::TableSetupColumn("Timer path", ImGuiTableColumnFlags_WidthStretch, 1.6f);
    ImGui::TableSetupColumn("Start", ImGuiTableColumnFlags_WidthFixed, 76.0f);
    ImGui::TableSetupColumn("Duration", ImGuiTableColumnFlags_WidthFixed, 82.0f);
    ImGui::TableSetupColumn("Self", ImGuiTableColumnFlags_WidthFixed, 72.0f);
    ImGui::TableSetupColumn("Frame %", ImGuiTableColumnFlags_WidthFixed, 74.0f);
    ImGui::TableSetupColumn("Cost", ImGuiTableColumnFlags_WidthStretch, 0.75f);
    ImGui::TableHeadersRow();

    for (std::size_t i = 0; i < snapshot.timeline.size(); ++i) {
        const auto& event = snapshot.timeline[i];
        const EventKind kind = classify(event);
        const double duration = event.kind == Timer::TimelineRecord::Kind::Timer
                              ? std::max(0.0, event.end_ms - event.start_ms) : 0.0;
        const double cost = event.kind == Timer::TimelineRecord::Kind::Timer
                          ? std::max(0.0, event.self_ms) : 0.0;
        const double percent = frameMs > 0.0 ? 100.0 * cost / frameMs : 0.0;

        const core::BaseLocalTask* task = event.task;
        for (std::uint64_t parent = event.parent_event_id; !task && parent;) {
            const auto found = byId.find(parent);
            if (found == byId.end()) break;
            task = found->second->task;
            parent = found->second->parent_event_id;
        }
        const auto owner = owners.find(task);
        core::BaseNode* node = owner == owners.end() ? nullptr : owner->second.node;
        const std::string nodePath = owner == owners.end() ? std::string() : owner->second.path;

        ImGui::PushID(static_cast<int>(i));
        ImGui::TableNextRow();
        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, rowColor(kind, percent));
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("%zu", i + 1);
        ImGui::TableSetColumnIndex(1);
        ImGui::TextColored(kindColor(kind), "%s", kindName(kind));
        ImGui::TableSetColumnIndex(2);
        std::string ownerLabel = nodePath.empty() ? "-" : nodePath;
        if (node) {
            if (ImGui::Selectable(ownerLabel.c_str(), false, ImGuiSelectableFlags_SpanAllColumns))
                m_target->revealNode(node);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Reveal this task owner in %s", m_target->d_name.getValue().c_str());
        } else ImGui::TextDisabled("%s", ownerLabel.c_str());
        ImGui::TableSetColumnIndex(3);
        if (event.kind == Timer::TimelineRecord::Kind::Value)
            ImGui::Text("%s = %.6g", event.path.c_str(), event.value);
        else
            ImGui::TextUnformatted(event.path.c_str());
        ImGui::TableSetColumnIndex(4);
        ImGui::Text("%.3f ms", event.start_ms);
        ImGui::TableSetColumnIndex(5);
        event.kind == Timer::TimelineRecord::Kind::Timer ? ImGui::Text("%.3f ms", duration)
                                                         : ImGui::TextDisabled("instant");
        ImGui::TableSetColumnIndex(6);
        event.kind == Timer::TimelineRecord::Kind::Timer ? ImGui::Text("%.3f", cost)
                                                         : ImGui::TextDisabled("-");
        ImGui::TableSetColumnIndex(7);
        ImGui::Text("%.2f%%", percent);
        ImGui::TableSetColumnIndex(8);
        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, heatColor(percent));
        char overlay[32];
        std::snprintf(overlay, sizeof(overlay), "%.2f%%", percent);
        ImGui::ProgressBar(static_cast<float>(std::clamp(percent / 100.0, 0.0, 1.0)),
                           ImVec2(-1, 0), overlay);
        ImGui::PopStyleColor();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Self cost %.3f ms of the complete %.3f ms scheduler frame", cost, frameMs);
        ImGui::PopID();
    }
    ImGui::EndTable();
}

void SchedulerTaskView::draw(MainWindow*) {
    drawAssociation();
    if (!m_target) {
        stopCaptureSession();
        ImGui::Spacing();
        ImGui::TextDisabled("Create or attach a Node View first. This window remains inactive until one is available.");
        return;
    }
    drawNodeControls();
    drawCaptureControls();

    auto frames = captures();
    if (!frames.empty()) {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(210.0f);
        const FrameCapture selected = currentCapture();
        char preview[96];
        std::snprintf(preview, sizeof(preview), "Frame #%llu (%.3f ms)",
                      static_cast<unsigned long long>(selected.snapshot ? selected.snapshot->capture.index : 0),
                      selected.snapshot ? selected.snapshot->capture.scope_ms : 0.0);
        if (ImGui::BeginCombo("##captureHistory", preview)) {
            if (ImGui::Selectable("Follow latest", m_followLatest)) m_followLatest = true;
            for (const auto& frame : frames) {
                char label[128];
                std::snprintf(label, sizeof(label), "#%llu  %.3f ms  %s",
                              static_cast<unsigned long long>(frame.snapshot->capture.index),
                              frame.snapshot->capture.scope_ms, frame.thread.c_str());
                const bool selectedFrame = !m_followLatest
                    && m_selectedCaptureIndex == frame.snapshot->capture.index;
                if (ImGui::Selectable(label, selectedFrame)) {
                    m_followLatest = false;
                    m_selectedCaptureIndex = frame.snapshot->capture.index;
                }
            }
            ImGui::EndCombo();
        }
    }
    drawFrame(currentCapture());
}

int SchedulerTaskViewRegistration = CustomGUIFactory::RegisterClass()
    .add<SchedulerTaskView>(SchedulerTaskView::getDescription());

} // namespace assist::visual
