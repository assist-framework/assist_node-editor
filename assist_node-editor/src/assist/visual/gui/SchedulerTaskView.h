#pragma once

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/model/Context.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/gui/NodeView.h>
#include <assist/visual/imgui.h>

namespace assist::visual {

/// Full-window scheduler capture which drives an existing NodeView.
///
/// This view deliberately owns no graph. It resolves its NodeView association
/// on every frame, so closing the editor cannot leave a dangling pointer.
class SchedulerTaskView final : public BaseCustomGUI {
public:
    using Timer = core::helper::AdvancedTimer;

    ~SchedulerTaskView() override { stopCaptureSession(); }

    static const char* getDescription() {
        return "Inspect one complete scheduler frame and control an associated Node View.";
    }
    const char* description() const override { return getDescription(); }

protected:
    void draw(MainWindow*) override;
    void onDisplayChanged(bool displayed) override {
        m_displayed = displayed;
        if (!displayed) stopCaptureSession();
    }

private:
    struct FrameCapture {
        Timer::SnapshotPtr snapshot;
        std::string thread;
    };

    enum class EventKind { Task, Transfer, Value, Step };

    struct OwnerInfo {
        core::BaseNode* node = nullptr;
        std::string path;
    };

    struct SavedThreadState {
        Timer::CaptureConfig config;
        bool recordingEnabled = true;
    };

    NodeView* resolveTarget(std::vector<NodeView*>* all = nullptr);
    void drawAssociation();
    void drawNodeControls();
    void drawCaptureControls();
    void drawFrame(const FrameCapture& frame);

    std::vector<std::pair<const void*, std::string>> schedulerChoices() const;
    void chooseDefaultScheduler();
    void selectScheduler(const std::string& name);
    void syncCaptureSession();
    void startCaptureSession();
    void stopCaptureSession();
    void configureNewThreads();
    void restartOwnedCapture();
    std::vector<FrameCapture> captures() const;
    FrameCapture currentCapture();

    static std::string lower(std::string value);
    static EventKind classify(const Timer::TimelineRecord& event);
    static const char* kindName(EventKind kind);
    static ImVec4 kindColor(EventKind kind);
    static ImVec4 heatColor(double percent);
    static ImU32 rowColor(EventKind kind, double percent);
    static std::unordered_map<const core::BaseLocalTask*, OwnerInfo> taskOwners();

    NodeView* m_target = nullptr; // validated against CustomGuiContainer every frame
    std::string m_targetName;
    std::string m_schedulerName;
    std::string m_runLabel;
    bool m_displayed = false;
    bool m_captureEnabled = true;
    bool m_paused = false;
    bool m_followLatest = true;
    bool m_sessionActive = false;
    std::uint64_t m_generation = 0;
    std::uint64_t m_selectedCaptureIndex = 0;
    Timer::SnapshotPtr m_heldSnapshot;
    std::string m_heldThread;
    std::map<std::thread::id, SavedThreadState> m_savedThreads;
    std::set<std::thread::id> m_configuredThreads;

    inline static unsigned s_activeViews = 0;
    inline static bool s_timerWasActive = false;
};

} // namespace assist::visual
