#pragma once

#include <node-editor.h>
#include <assist/core/model/Base.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/Utils.h>
#include <assist/visual/Icons.h>
#include <cstdint>
#include <string>

namespace assist::visual {

class LinkGui;
class BaseSocket;
// State used by the native icon renderer and presentation snapshots.
std::pair<bool, bool> socket_visual_state(const BaseSocket& socket);

inline ImColor type_to_color(const std::type_info & type_info,int alpha) {
    int type = type_info.hash_code();
    unsigned char R = (type & 0xff);
    unsigned char G = (type & 0xff00) >> 8;
    unsigned char B = (type & 0xff0000) >> 16;

    return ImColor(R*(alpha/255.0), G*(alpha/255.0), B*(alpha/255.0),alpha);
}

// Optional presentation-only type identity for metadata-backed endpoints.
// Real Assist data continue to use RTTI; transient editors can provide the
// declared C++ type without changing connection semantics or instantiating it.
class SocketTypeColorHint : public core::InternalData {
public:
    explicit SocketTypeColorHint(std::string typeName)
        : m_typeName(std::move(typeName)) {}
    const std::string& typeName() const { return m_typeName; }
    void setTypeName(std::string typeName) { m_typeName = std::move(typeName); }
private:
    std::string m_typeName;
};

inline ImColor type_name_to_color(const std::string& typeName, int alpha) {
    std::uint32_t hash = 2166136261u;
    for (const unsigned char byte : typeName) {
        hash ^= byte;
        hash *= 16777619u;
    }
    const unsigned char r = static_cast<unsigned char>(hash & 0xffu);
    const unsigned char g = static_cast<unsigned char>((hash >> 8u) & 0xffu);
    const unsigned char b = static_cast<unsigned char>((hash >> 16u) & 0xffu);
    return ImColor(static_cast<int>(r) * alpha / 255,
                   static_cast<int>(g) * alpha / 255,
                   static_cast<int>(b) * alpha / 255,
                   alpha);
}


class BaseSocket : public core::Allocator {
public:

    BaseSocket(NodePinGui * pin)
        : m_ID(this)
        , m_pin(pin)
    {}

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    ~BaseSocket() override {
        BaseSocket::destroySentinelle();
        m_ID = ed::PinId::Invalid;
    }

    inline ed::PinId getId() const { return m_ID; }

    const char * getName();

    virtual SocketIconKind iconKind() const = 0;
    virtual bool presentationTypeColor(ImColor&, int) const { return false; }
    virtual bool presentationState(bool&, bool&) const { return false; }

    virtual const std::type_info& getSocketTypeInfo() const = 0;

    virtual bool canConnect(BaseSocket * p, std::stringstream *err) = 0;

    virtual void connect(BaseSocket * p)  = 0;

    virtual void disconnect(BaseSocket * p) = 0;

    virtual SocketType type() const = 0; // true input / false output

    virtual unsigned getNbEvent() = 0;

    virtual void update_links() = 0;

    inline void get_links(std::unordered_set<LinkGui*> & links) {
        update_links();
        for (unsigned i=0;i<m_links.size();i++) {
            links.insert(m_links[i].get());
        }
    }

    inline std::vector<std::shared_ptr<LinkGui>>& get_raw_links() {
        return m_links;
    }

    inline NodePinGui* get_pin() { return m_pin; }

    bool isVisible() const {
        return visibility || isForcedVisible();
    }

    bool isForcedVisible() const {
        return m_forcedVisibilityFrame == s_visibilityFrame;
    }

    bool isExplicitlyVisible() const {
        return visibility;
    }

    void finishFrame() {}

    static void beginVisibilityFrame() { ++s_visibilityFrame; }

    // Transient graph-only visibility. Unlike setVisibility(), this never
    // writes the saved SOFA/ASSIST pin visibility preference.
    void revealForCurrentFrame() { forceVisibleForCurrentFrame(); }


    void setVisibility(bool b) {
        visibility = b;
    }

    virtual void notify_connected(BaseSocket*);

    virtual core::BaseConnectable * getConnectable() = 0;

    virtual core::ContainerContext * getContainerContext() {
        return getConnectable()->getConnectableOwner()->getContainerContext();
    }

    virtual BaseSocket * realSocket() { return this; }

protected:
    void forceVisibleForCurrentFrame() { m_forcedVisibilityFrame = s_visibilityFrame; }

    ed::PinId m_ID;
    std::vector<std::shared_ptr<LinkGui> > m_links;
    NodePinGui * m_pin;

    bool visibility = false;
    inline static std::uint64_t s_visibilityFrame = 1;
    std::uint64_t m_forcedVisibilityFrame = 0;
};

inline ImColor socket_type_to_color(const BaseSocket& socket, int alpha) {
    ImColor captured;
    if (socket.presentationTypeColor(captured, alpha)) return captured;
    auto* connectable = const_cast<BaseSocket&>(socket).getConnectable();
    if (connectable) {
        if (const auto* hint = connectable->internalData().get<SocketTypeColorHint>())
            return type_name_to_color(hint->typeName(), alpha);
    }
    return type_to_color(socket.getSocketTypeInfo(), alpha);
}

class SocketData_InOut : public BaseSocket {
public:

    SocketData_InOut(core::BaseDataSignal * p, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(p) {}

    SocketIconKind iconKind() const override { return SocketIconKind::CircleDiamond; }

    const std::type_info& getSocketTypeInfo() const override { return getOwner()->getDataTypeInfo(); }

    SocketType type() const override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    core::BaseDataSignal * getOwner() const { return m_owner; }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    core::BaseConnectable * getConnectable() override { return m_owner; }

private:
    core::BaseDataSignal * m_owner;
};

class SocketData_In : public BaseSocket {
public:

    SocketData_In(core::BaseDataSignal * p, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(p) {}

    SocketIconKind iconKind() const override { return SocketIconKind::Diamond; }

    const std::type_info& getSocketTypeInfo() const override { return getOwner()->getDataTypeInfo(); }

    SocketType type() const override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    core::BaseDataSignal * getOwner() const { return m_owner; }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    core::BaseConnectable * getConnectable() override { return m_owner; }

private:
    core::BaseDataSignal * m_owner;
};


class SocketData_Out : public BaseSocket {
public:
    SocketData_Out(core::BaseDataSignal * owner, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(owner) {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getDataTypeInfo(); }

    SocketIconKind iconKind() const override { return SocketIconKind::Diamond; }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() const override { return OUTPUT; }

    unsigned getNbEvent() override { return m_owner->getNbModification(); }

    core::BaseDataSignal * getOwner() const { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

protected:
    core::BaseDataSignal * m_owner;
};


class SocketInterface : public SocketData_Out {
public:
    SocketInterface(core::BaseDataSignal * owner, NodePinGui * pin)
        : SocketData_Out(owner,pin) {}

    SocketIconKind iconKind() const override { return SocketIconKind::Interface; }

};

class SocketLink_In : public BaseSocket {
public:
    SocketLink_In(core::BaseDataLinkIn * owner, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(owner) {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getDataTypeInfo(); }

    SocketIconKind iconKind() const override { return SocketIconKind::Circle; }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() const override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    core::BaseDataLinkIn * getOwner() const { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

private:
    core::BaseDataLinkIn * m_owner;
};

class SocketLink_Out : public BaseSocket {
public:
    SocketLink_Out(core::BaseDataLinkOut * owner, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(owner) {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getDataTypeInfo(); }

    SocketIconKind iconKind() const override { return SocketIconKind::Circle; }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() const override { return OUTPUT; }

    unsigned getNbEvent() override { return 0; }

    core::BaseDataLinkOut * getOwner() const { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

protected:
    core::BaseDataLinkOut * m_owner;
};

class SocketSignal_In : public BaseSocket {
public:
    SocketSignal_In(core::TaskInput_BaseConnectable * owner, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(owner)
    {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getSignalTypeInfo(); }

    SocketIconKind iconKind() const override { return SocketIconKind::Flow; }

    SocketType type() const override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;
    
    core::TaskInput_BaseConnectable * getOwner() const { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

protected:
    core::TaskInput_BaseConnectable * m_owner;
};

class SocketSignal_Out : public BaseSocket {
public:
    SocketSignal_Out(core::BaseSignalOut * owner, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(owner) {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getSignalTypeInfo(); }

    SocketIconKind iconKind() const override { return SocketIconKind::Flow; }
    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() const override { return OUTPUT; }

    unsigned getNbEvent() override { return m_owner->getNbEvent(); }

    core::BaseSignalOut * getOwner() { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

private:
    core::BaseSignalOut * m_owner;
};

class SocketListInput : public BaseSocket {
public:
    SocketListInput(core::BaseDataListInput * owner, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(owner) {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getDataTypeInfo(); }

    SocketIconKind iconKind() const override { return SocketIconKind::Grid; }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() const override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    core::BaseDataListInput * getOwner() { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

private:
    core::BaseDataListInput * m_owner;
};

class SocketListOutput : public BaseSocket {
public:
    SocketListOutput(core::BaseDataListOutput * owner, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(owner) {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getDataTypeInfo(); }

    SocketIconKind iconKind() const override { return SocketIconKind::Grid; }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() const override { return OUTPUT; }

    unsigned getNbEvent() override { return 0; }

    core::BaseDataListOutput * getOwner() { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

private:
    core::BaseDataListOutput * m_owner;
};

}
