#pragma once

#include <assist/core/model/BaseData.h>

namespace assist::visual {

// Non-owning, lifetime-checked source handle for NodeView presentation records.
// Keeping it in the visual module prevents Core from depending on graph views.
class DataViewReference : public core::Base {
public:
    DataViewReference() = default;
    explicit DataViewReference(core::BaseData* source) { bind(source); }

    DataViewReference(const DataViewReference&) = delete;
    DataViewReference& operator=(const DataViewReference&) = delete;
    DataViewReference(DataViewReference&&) = delete;
    DataViewReference& operator=(DataViewReference&&) = delete;

    ~DataViewReference() { reset(); }

    bool bind(core::BaseData* source) {
        if (source == m_source) return true;
        auto* guard = source ? dynamic_cast<core::Allocator*>(source) : nullptr;
        if (source && !guard) return false;
        reset();
        m_source = source;
        m_guard = guard;
        if (m_guard) {
            m_guard->add_delete_callback(this, [this]() {
                m_source = nullptr;
                m_guard = nullptr;
            });
        }
        return true;
    }

    void reset() {
        auto* guard = m_guard;
        m_guard = nullptr;
        m_source = nullptr;
        if (guard) guard->del_delete_callback(this);
    }

    core::BaseData* source() const { return m_source; }
    bool connected() const { return m_source != nullptr; }

private:
    core::BaseData* m_source = nullptr;
    core::Allocator* m_guard = nullptr;
};

} // namespace assist::visual
