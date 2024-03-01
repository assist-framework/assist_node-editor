#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>

#define PIN_RIGHT_SHIFT 32

namespace assist::visual {

class NodeView;
class LinkGui;

class Connectable : public core::Base {
public:

    virtual core::BaseConnectable::WPtr getBaseConnectable(bool type) = 0;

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

class DataSignalPinIn : public GuiPinData {
public:

    typedef std::shared_ptr<DataSignalPinIn> SPtr;
    typedef std::weak_ptr<DataSignalPinIn> WPtr;

    DataSignalPinIn(Connectable * owner,BaseNodeGui * owner_node)
    : GuiPinData(owner,owner_node) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

    bool type() override { return true; }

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

class PinDataIn : public PinIn {
public:

    typedef std::shared_ptr<PinDataIn> SPtr;
    typedef std::weak_ptr<PinDataIn> WPtr;

    PinDataIn(Connectable * owner,BaseNodeGui * owner_node)
    : PinIn(owner,owner_node) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255);

};

class PinDataOut : public PinOut {
public:

    typedef std::shared_ptr<PinDataOut> SPtr;
    typedef std::weak_ptr<PinDataOut> WPtr;

    PinDataOut(Connectable * owner,BaseNodeGui * owner_node)
    : PinOut(owner,owner_node) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255);

};

class PinSignalOut : public PinOut {
public:

    typedef std::shared_ptr<PinSignalOut> SPtr;
    typedef std::weak_ptr<PinSignalOut> WPtr;

    PinSignalOut(Connectable * owner,BaseNodeGui * owner_node)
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

class NodePinGui : public core::InternalDataContainer::InternalData, public virtual Connectable {
public :

    typedef std::shared_ptr<NodePinGui> SPtr;

    virtual ~NodePinGui() {}

    virtual float draw(NodeView * fw,unsigned size) = 0;

    virtual void draw_links(NodeView * ) = 0;

    virtual std::string getInternalDataName() { return "NodePinGui"; }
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
        if (auto p = dynamic_cast<core::BaseParameter*>(in)) p->addFlag(core::BaseParameter::EXPORT_IN);
        if (auto p = dynamic_cast<core::BaseParameter*>(out)) p->addFlag(core::BaseParameter::EXPORT_OUT);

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




class ParamInPin : public NodePinGui {
public:

    ParamInPin(core::BaseParameter::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()) {}

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable::WPtr getBaseConnectable(bool type) override {
        if (type) return m_owner;
        else return core::BaseConnectable::WPtr();
    }

    float draw(NodeView * fw,unsigned ) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

        PinDataIn::SPtr pin_in = owner->internalData().get_or_create<PinIn,PinDataIn>(this,m_owner_node).lock();

        bool connected = true;//owner->isConnected();
        int alpha = INVALID_ALPHA;
        if (connected /*&& owner->getLinked()->isValid()*/) alpha = VALID_ALPHA;
        pin_in->draw(fw,true,alpha);

        ImGui::SameLine(0);
        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);


        ImGui::Text("%s",owner->getName().c_str());

        return calc;
    }

    void draw_links(NodeView * /*n*/) override {
//        auto owner = m_owner.lock();
//        if(!owner) return;

//        m_internal_link.set_links(owner.get(),owner->getLinked());
//        m_internal_link.draw_link(n);
    }

    void getLinks(std::vector<LinkGui*> & /*links*/) override {
//        links.push_back(&m_internal_link);
    }

    bool canConnect(bool /*type*/,Connectable * /*c*/) override {
//        if (! type) return false;
//        auto d = c->getBaseConnectable().lock();
//        if (! d) return false;
//        auto owner = m_owner.lock();
//        if(!owner) return false;
//        return owner->canConnect(c->getTypeInfo());
        return false;
    }

    void connect(bool /*type*/,Connectable * /*c*/) override {
//        if (! type) return;

//        auto owner = m_owner.lock();
//        if(!owner) return ;

//        auto d = c->getBaseConnectable().lock();
//        if (d) owner->connect(d.get());
    }

    void disconnect(bool /*type*/,Connectable * /*c*/) {
//        if (! type) return;

//        auto owner = m_owner.lock();
//        if(!owner) return ;

//        auto d = c->getBaseConnectable().lock();
//        if (d) owner->disconnect(d.get());
    }

private:
//    LinkGui m_internal_link;
    core::BaseParameter::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
};

class ParamOutPin : public NodePinGui {
public:

    ParamOutPin(core::BaseParameter::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()) {}

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable::WPtr getBaseConnectable(bool type) override {
        if (type) return core::BaseConnectable::WPtr();
        else return m_owner;
    }

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - PIN_RIGHT_SHIFT);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        PinDataOut::SPtr pin_out = owner->internalData().get_or_create<PinOut,PinDataOut>(this,m_owner_node).lock();

        ImGui::Text("%s",owner->getName().c_str());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        int alpha = INVALID_ALPHA;
        if (owner->isValid()) alpha = VALID_ALPHA;

        pin_out->draw(fw,true,alpha);

        return calc;
    }

    void draw_links(NodeView * /*n*/) override {
//        auto owner = m_owner.lock();
//        if(!owner) return;

//        m_internal_link.set_links(owner.get(),owner->getLinked());
//        m_internal_link.draw_link(n);
    }

    void getLinks(std::vector<LinkGui*> & /*links*/) override {
//        links.push_back(&m_internal_link);
    }

    bool canConnect(bool /*type*/,Connectable * /*c*/) override {
//        if (! type) return false;
//        auto d = c->getBaseConnectable().lock();
//        if (! d) return false;
//        auto owner = m_owner.lock();
//        if(!owner) return false;
//        return owner->canConnect(c->getTypeInfo());
        return false;
    }

    void connect(bool /*type*/,Connectable * /*c*/) override {
//        if (! type) return;

//        auto owner = m_owner.lock();
//        if(!owner) return ;

//        auto d = c->getBaseConnectable().lock();
//        if (d) owner->connect(d.get());
    }

    void disconnect(bool /*type*/,Connectable * /*c*/) {
//        if (! type) return;

//        auto owner = m_owner.lock();
//        if(!owner) return ;

//        auto d = c->getBaseConnectable().lock();
//        if (d) owner->disconnect(d.get());
    }

private:
//    LinkGui m_internal_link;
    core::BaseParameter::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
};

}

