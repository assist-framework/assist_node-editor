#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/visual/node-editor.h>

namespace assist::visual {

class NodeView;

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

    virtual inline void connect(GuiPinData * p) {
        if (p->type() == type()) return;

        if (type()) m_owner->connect(p->getOwner());
        else p->getOwner()->connect(m_owner);
    }

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) = 0;

    std::string getInternalDataName() { return "GuiPinData"; }

    const std::type_info & getTypeInfo() { return m_info; }

    inline Connectable * getOwner() { return m_owner; }
protected:

    virtual bool type() = 0; // true input / false output

    ed::PinId m_ID;
    Connectable * m_owner;

    const std::type_info & m_info;
};

class PinIn : public GuiPinData {
public:

    PinIn(Connectable * owner)
    : GuiPinData(owner) {}

    void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

    bool type() override { return true; }

};

class PinOut : public GuiPinData {
public:

    PinOut(Connectable * owner)
    : GuiPinData(owner) {}

    void draw(NodeView * fw, bool callBack = true, int alpha = 255);

    bool type() override { return false; }
};

class DataPinOut : public PinOut {
public:

    DataPinOut(Connectable * owner)
    : PinOut(owner) {}

    void draw(NodeView * fw, bool callBack = true, int alpha = 255);

    bool type() override { return false; }
};



class SigPinIn : public GuiPinData {
public:

	SigPinIn(Connectable * owner)
			: GuiPinData(owner) {}

	void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

	virtual inline void connect(GuiPinData * p) override
	{
		p->connect(this);
	}

	bool type() override { return true; }

};

class SigPinOut : public GuiPinData {
public:

	SigPinOut(Connectable * owner)
			: GuiPinData(owner) {}

	void draw(NodeView * fw, bool callBack = true, int alpha = 255);

	bool type() override { return false; }
};


class LinkGui
{
public:

	virtual ~LinkGui() = default;
	virtual void draw_links(NodeView * fw) = 0;


	virtual void disconnect() = 0;
};

class DataLinkGui :   public LinkGui, public core::InternalDataContainer::InternalData, public virtual Connectable
{
public :

	virtual ~DataLinkGui() = default;
	virtual float draw(NodeView * fw,unsigned size) = 0;

    virtual std::string getInternalDataName() { return "DataLinkGui"; }


};

class DataLinkInput
{
public :

	virtual ~DataLinkInput() = default;


    core::BaseDataLink* m_link;

};

class SignalPinGui : public core::InternalDataContainer::InternalData, public Connectable
{
public :

	SignalPinGui(core::BaseSignal* owner) : m_owner(owner) {};

	virtual float draw(NodeView * fw,unsigned sizes) = 0;

	virtual void draw_links(NodeView * fw) = 0;

	core::BaseSignal* getOwner() { return m_owner; }

protected:
	core::BaseSignal* m_owner;

};

class SignalLinkGui : public LinkGui
{
public :

	SignalLinkGui(core::BaseSignal * in, core::BaseSignal * out)
	: m_in(in)
	, m_out(out)
	, m_ID(this)
	{	}

    virtual void draw_links(NodeView * ) override
	{
		GuiPinData *pin_in = m_in->internalData().get<SigPinIn>();
		GuiPinData *pin_out = m_out->internalData().get<SigPinOut>();

		if ((pin_in == NULL) || (pin_out == NULL)) return;

		if (pin_out == NULL) return;


		ImColor color_link(153, 102, 51);
//		if(m_link->hasOption(core::LinkOption::NO_CALLBACK))
		ed::Link(m_ID, pin_in->getId(), pin_out->getId(), color_link, 2.0f);

	}

	virtual void disconnect() override;

	core::BaseSignal * getDest() {return m_in;};


protected:
	core::BaseSignal * m_in;
	core::BaseSignal * m_out;

	ed::LinkId m_ID;
};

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

