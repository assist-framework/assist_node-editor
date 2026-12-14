#pragma once

#include <cstdint>

namespace assist::visual {

// Per-view dwell timer, independent of ImGui's shared item-hover timer. Calling
// this several times during layout/drawing must not restart the same hover.
class HoverDelay {
public:
    static constexpr double seconds = 0.4;

    bool ready(std::uintptr_t owner, std::uintptr_t detail, int frame, double now) {
        if (!owner) { reset(); return false; }
        if (owner != m_owner || detail != m_detail || frame > m_lastFrame + 1
            || frame < m_lastFrame || now < m_started) {
            m_owner = owner;
            m_detail = detail;
            m_started = now;
        }
        m_lastFrame = frame;
        return now - m_started >= seconds;
    }
    void reset() { m_owner = m_detail = 0; m_lastFrame = -1; m_started = 0; }

private:
    std::uintptr_t m_owner = 0, m_detail = 0;
    int m_lastFrame = -1;
    double m_started = 0;
};

} // namespace assist::visual
