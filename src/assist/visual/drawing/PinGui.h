#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>

namespace assist::visual {

class NodeView;
class LinkGui;

class Connectable : public core::Base {
public:

    virtual core::BaseDataContainer::WPtr getDataContainer() = 0;

    virtual bool canConnect(bool type, Connectable * c) = 0;

    virtual void connect(bool type, Connectable * c) = 0;

    virtual void disconnect(bool type, Connectable * c) = 0;

    virtual void getLinks(std::vector<LinkGui*> & links) = 0;

};

class GuiPinData : public core::InternalDataContainer::InternalData {
public:

    GuiPinData(Connectable * owner,BaseNodeGui * owner_node)
    : m_ID(this)
    , m_owner(owner)
    , m_owner_node(owner_node)
    , m_info(owner->getTypeInfo())
    {}

    virtual ~GuiPinData() { }

    inline ed::PinId getId() const { return m_ID; }

    inline bool canConnect(GuiPinData * p) {
        if (type() == p->type()) return false;
        return m_owner->canConnect(type(), p->getOwner());
    }

    virtual inline void connect(GuiPinData * p) {
        if (type() == p->type()) return;
        m_owner->connect(type(), p->getOwner());
    }

    inline void disconnect(GuiPinData * p) {
        if (type() == p->type()) return;
        m_owner->disconnect(type(), p->getOwner());
    }

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) = 0;

    std::string getInternalDataName() { return "GuiPinData"; }

    const std::type_info & getTypeInfo() { return m_info; }

    inline Connectable * getOwner() { return m_owner; }

    virtual bool type() = 0; // true input / false output

    inline BaseNodeGui * getOwnerNode() { return m_owner_node; }

protected:
    ed::PinId m_ID;
    Connectable * m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_info;
};

class PinIn : public GuiPinData {
public:

    typedef std::shared_ptr<PinIn> SPtr;
    typedef std::weak_ptr<PinIn> WPtr;

    PinIn(Connectable * owner,BaseNodeGui * owner_node)
    : GuiPinData(owner,owner_node) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

    bool type() override { return true; }

};

class PinOut : public GuiPinData {
public:

    typedef std::shared_ptr<PinOut> SPtr;
    typedef std::weak_ptr<PinOut> WPtr;

    PinOut(Connectable * owner,BaseNodeGui * owner_node)
    : GuiPinData(owner,owner_node) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255);

    virtual bool type() override { return false; }
};

class PinDataOut : public PinOut {
public:

    typedef std::shared_ptr<PinDataOut> SPtr;
    typedef std::weak_ptr<PinDataOut> WPtr;

    PinDataOut(Connectable * owner,BaseNodeGui * owner_node)
    : PinOut(owner,owner_node) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255);

};


class PinSig : public PinIn {
public:

    typedef std::shared_ptr<PinSig> SPtr;
    typedef std::weak_ptr<PinSig> WPtr;

    PinSig(Connectable * owner,BaseNodeGui * owner_node)
    : PinIn(owner,owner_node) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

};

class PinList : public PinIn {
public:

    typedef std::shared_ptr<PinList> SPtr;
    typedef std::weak_ptr<PinList> WPtr;

    PinList(Connectable * owner,BaseNodeGui * owner_node)
    : PinIn(owner,owner_node) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

};

class LinkGui {
public:

    typedef std::shared_ptr<LinkGui> SPtr;
    typedef std::weak_ptr<LinkGui> WPtr;

    LinkGui()
    : m_linkID(this)
    , m_in(NULL)
    , m_out(NULL) {}

    void draw_link(NodeView * fw);

    inline void disconnect() {
        PinIn::SPtr pin_in = getPinIn();
        if (pin_in == NULL) return;

        PinOut::SPtr pin_out = getPinOut();
        if (pin_out == NULL) return;

        pin_out->disconnect(pin_in.get());
        pin_in->disconnect(pin_out.get());
    }


    PinIn::SPtr getPinIn() {
        if (m_in==NULL) return NULL;
        return m_in->internalData().get<PinIn>().lock();
    }

    PinOut::SPtr getPinOut() {
        if (m_out == NULL) return NULL;
        return m_out->internalData().get<PinOut>().lock();
    }

    inline void set_links(core::InternalDataOwner* in, core::InternalDataOwner* out) {
        m_in = in;
        m_out = out;
    }

private:
    char m_src_strenght[sizeof(ax::NodeEditor::Detail::Pin)];
    char m_dst_strenght[sizeof(ax::NodeEditor::Detail::Pin)];

    ed::LinkId m_linkID;
    core::InternalDataOwner* m_in;
    core::InternalDataOwner* m_out;
};

}

