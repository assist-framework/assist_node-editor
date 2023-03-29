#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/Links.h>
#include <external_imgui-node-editor.h>

namespace assist::visual {

class FlowView;

class Connectable : public core::Base {
public:


    virtual bool canConnect(Connectable * c) = 0;

    virtual void connect(Connectable * c) = 0;

};

class GuiPinData : public core::InternalDataContainer::InternalData {
public:

    GuiPinData(Connectable * owner)
    : m_ID(this)
    , m_owner(owner)
    , m_info(owner->getTypeInfo()) {}

    virtual ~GuiPinData() { }

    inline ed::PinId getId() const { return m_ID; }

    inline bool canConnect(GuiPinData * p) {
        if (p->type() == type()) return false;

        if (type()) return m_owner->canConnect(p->getOwner());
        else return p->getOwner()->canConnect(m_owner);
    }

    inline void connect(GuiPinData * p) {
        if (p->type() == type()) return;

        if (type()) m_owner->connect(p->getOwner());
        else p->getOwner()->connect(m_owner);
    }

    virtual void draw(FlowView * fw, bool callBack = true) = 0;

    std::string getInternalDataName() { return "GuiPinData"; }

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

    void draw(FlowView * fw, bool callBack = true) override;

    bool type() override { return true; }

};

class PinOut : public GuiPinData {
public:

    PinOut(Connectable * owner)
    : GuiPinData(owner) {}

    void draw(FlowView * fw, bool callBack = true);

    bool type() override { return false; }
};

class DataLinkGui : public core::InternalDataContainer::InternalData, public virtual Connectable {
public :

    virtual float draw(FlowView * fw,unsigned size) = 0;

    virtual void draw_links(FlowView * fw) = 0;

    virtual void disconnect() = 0;

    virtual std::string getInternalDataName() { return "DataLinkGui"; }

};


}

