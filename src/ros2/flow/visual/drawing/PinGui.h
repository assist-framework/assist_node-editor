#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/model/Links.h>
#include <external_imgui-node-editor.h>

namespace ros2::flow::visual {

class FlowView;

class Connectable {
public:

    virtual bool canConnect(Connectable * c) = 0;

    virtual void connect(Connectable * c) = 0;

    virtual void disconnect() = 0;

    virtual const std::type_info & getTypeInfo() const = 0;

};

class GuiPinData : public flow::InternalDataContainer::InternalData {
public:

    GuiPinData(Connectable * owner)
    : m_ID(this)
    , m_owner(owner)
    , m_info(owner->getTypeInfo()) {}

    virtual ~GuiPinData() { }

    inline ed::PinId getId() const { return m_ID; }

    inline bool canConnect(GuiPinData * p) {
        if (p->type() == type()) return false;
        return m_owner->canConnect(p->getOwner());
    }

    inline void connect(GuiPinData * p) {
        if (p->type() == type()) return;
        m_owner->connect(p->getOwner());
    }

    virtual void draw(FlowView * fw) = 0;

protected:
    virtual bool type() = 0; // true input / false output

    inline Connectable * getOwner() { return m_owner; }

    ed::PinId m_ID;
    Connectable * m_owner;

    const std::type_info & m_info;
};

class PinIn : public GuiPinData {
public:

    PinIn(Connectable * owner)
    : GuiPinData(owner) {}

    void draw(FlowView * fw) override;

    bool type() override { return true; }

};

class PinOut : public GuiPinData {
public:

    PinOut(Connectable * owner)
    : GuiPinData(owner) {}

    void draw(FlowView * fw);

    bool type() override { return false; }
};

class DataLinkGui : public flow::InternalDataContainer::InternalData, public virtual Connectable {
public :

    virtual float draw(FlowView * fw,unsigned size) = 0;

    virtual bool canConnect(Connectable * c) = 0;

    virtual void connect(Connectable * c) = 0;

    virtual void disconnect() = 0;

    virtual const std::type_info & getTypeInfo() const = 0;
};


}

