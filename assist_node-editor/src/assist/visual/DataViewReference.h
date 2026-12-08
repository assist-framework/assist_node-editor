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

// A visual cable route is also non-owning. Keep its remote endpoint guarded:
// the corresponding model node may be deleted before the next .view save.
class DataViewPeerReference : public core::Base {
public:
    explicit DataViewPeerReference(core::BaseConnectable* peer) : m_peer(peer) {
        if (m_peer)
            m_peer->add_delete_callback(this, [this]() { m_peer = nullptr; });
    }
    DataViewPeerReference(const DataViewPeerReference&) = delete;
    DataViewPeerReference& operator=(const DataViewPeerReference&) = delete;
    ~DataViewPeerReference() {
        if (m_peer) m_peer->del_delete_callback(this);
    }
    core::BaseConnectable* peer() const { return m_peer; }

private:
    core::BaseConnectable* m_peer = nullptr;
};

} // namespace assist::visual
