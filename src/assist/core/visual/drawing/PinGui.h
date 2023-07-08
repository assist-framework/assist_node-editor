#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/visual/node-editor.h>

namespace assist::visual {

class NodeView;

class Connectable : public core::Base {
public:

    virtual core::BaseDataContainer::WPtr getData() = 0;

    //data cannot handle connections
    virtual bool canHandleConnection() = 0;

    virtual bool canConnect(bool type, Connectable * c) = 0;

    virtual void connect(bool type, Connectable * c) = 0;

    virtual void disconnect(bool type, Connectable * c) = 0;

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

protected:
    ed::PinId m_ID;
    Connectable * m_owner;

    const std::type_info & m_info;
};

class PinIn : public GuiPinData {
public:

    PinIn(Connectable * owner)
    : GuiPinData(owner) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

    bool type() override { return true; }

};

class PinOut : public GuiPinData {
public:

    PinOut(Connectable * owner)
    : GuiPinData(owner) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255);

    virtual bool type() override { return false; }
};

class PinDataOut : public PinOut {
public:

    PinDataOut(Connectable * owner)
    : PinOut(owner) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255);

};


class PinSig : public PinIn {
public:

    PinSig(Connectable * owner)
    : PinIn(owner) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

};

class PinList : public PinIn {
public:

    PinList(Connectable * owner)
    : PinIn(owner) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

};

class LinkGui {
public:

    LinkGui()
    : m_linkID(this)
    , m_in(NULL)
    , m_out(NULL) {}

    inline void draw_link(NodeView * /*fw*/) {
        if (m_in == NULL) return;
        if (m_out == NULL) return;

        GuiPinData * pin_in = m_in->internalData().get<PinIn>();
        if (pin_in == NULL) return;

        PinOut * pin_out = m_out->internalData().get<PinOut>();
        if (pin_out == NULL) return;

        ImColor color_link(255,255,255);

//		if(m_link->hasOption(core::LinkOption::NO_CALLBACK))
            ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);
//		else
//			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);
    }

    inline void disconnect() {
        if (m_in==NULL) return;
        if (m_out==NULL) return;

        PinIn * pin_in = m_in->internalData().get<PinIn>();
        if (pin_in == NULL) return;

        PinOut * pin_out = m_out->internalData().get<PinOut>();
        if (pin_out == NULL) return;

        if(dynamic_cast<core::BaseDataLinkOut*>(m_out))
            pin_out->disconnect(pin_in);
        else
            pin_in->disconnect(pin_out);
    }

    inline void set_links(core::InternalDataOwner* in, core::InternalDataOwner* out) {
        m_in = in;
        m_out = out;
    }

private:
    ed::LinkId m_linkID;
    core::InternalDataOwner* m_in;
    core::InternalDataOwner* m_out;
};



//class DataLinkInput
//{
//public :

//    virtual ~DataLinkInput() = default;


//    core::BaseDataLink* m_link;

//};

//class SignalPinGui {
//public :

////    SignalPinGui(core::Signal* owner)
////    : m_owner(owner) {}

////    virtual float draw(NodeView * fw,unsigned sizes) = 0;

////    virtual void draw_links(NodeView * fw) = 0;

//    virtual core::Signal* getOwner() = 0;

////protected:
////    core::Signal* m_owner;

//};

//class SignalLinkGui : public LinkGui
//{
//public :

//	SignalLinkGui(core::BaseSignal * in, core::BaseSignal * out)
//	: m_in(in)
//	, m_out(out)
//	, m_ID(this)
//	{	}

//    virtual void draw_links(NodeView * ) override
//	{
//		GuiPinData *pin_in = m_in->internalData().get<SigPinIn>();
//		GuiPinData *pin_out = m_out->internalData().get<SigPinOut>();

//		if ((pin_in == NULL) || (pin_out == NULL)) return;

//		if (pin_out == NULL) return;


//		ImColor color_link(153, 102, 51);
////		if(m_link->hasOption(core::LinkOption::NO_CALLBACK))
//		ed::Link(m_ID, pin_in->getId(), pin_out->getId(), color_link, 2.0f);

//	}

//	virtual void disconnect() override;

//	core::BaseSignal * getDest() {return m_in;};


//protected:
//	core::BaseSignal * m_in;
//	core::BaseSignal * m_out;

//	ed::LinkId m_ID;
//};

//
//
//class CompoPinIn : public GuiPinData {
//public:
//
//	CompoPinIn(Connectable * owner)
//			: GuiPinData(owner) {}
//
//	void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;
//
//	virtual inline void connect(GuiPinData * p) override
//	{
//		p->connect(this);
//	}
//
//	bool type() override { return true; }
//
//};
//
//
//class CompositePinGui : public core::InternalDataContainer::InternalData, public Connectable
//{
//public :
//
//	CompositePinGui(core::BaseDataComposite* owner) : m_owner(owner) {};
//
//	virtual float draw(NodeView * fw,unsigned sizes) = 0;
//
//	virtual void draw_links(NodeView * fw) = 0;
//
//	core::BaseDataComposite* getOwner() { return m_owner; }
//
//protected:
//	core::BaseDataComposite* m_owner;
//
//};
//
//
//class CompositeLinkGui : public LinkGui
//{
//public :
//
//	CompositeLinkGui(core::BaseDataComposite * in, core::BaseDataComposite * out)
//			: m_in(in)
//			, m_out(out)
//			, m_ID(this)
//	{	}
//
//	virtual void draw_links(NodeView * ) override
//	{
//		GuiPinData *pin_in = m_in->internalData().get<SigPinIn>();
//		GuiPinData *pin_out = m_out->internalData().get<SigPinOut>();
//
//		if ((pin_in == NULL) || (pin_out == NULL)) return;
//
//		if (pin_out == NULL) return;
//
//
//		ImColor color_link(153, 102, 51);
////		if(m_link->hasOption(core::LinkOption::NO_CALLBACK))
//		ed::Link(m_ID, pin_in->getId(), pin_out->getId(), color_link, 2.0f);
//
//	}
//
//	virtual void disconnect() override;
//
//	core::BaseDataComposite * getDest() {return m_in;};
//
//
//protected:
//	core::BaseDataComposite * m_in;
//	core::BaseDataComposite * m_out;
//
//	ed::LinkId m_ID;
//};


}

