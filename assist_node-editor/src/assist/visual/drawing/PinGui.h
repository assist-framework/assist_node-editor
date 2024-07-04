#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/ParamInternalData.h>

#define PIN_RIGHT_SHIFT 32

namespace assist::visual {

class NodeView;
class LinkGui;

class Connectable : public core::Base {
public:

    virtual core::BaseConnectable::WPtr getBaseConnectable(bool type) = 0;

//    virtual bool canConnect(bool type, Connectable * c) = 0;

//    virtual void connect(bool type, Connectable * c) = 0;

//    virtual void disconnect(bool type, Connectable * c) = 0;

    bool canConnect(bool type,Connectable * c) {
        auto owner = getBaseConnectable(type).lock();
        if(!owner) return false;

        if (type) return owner->canAddInput(c->getBaseConnectable(false).lock().get());
        else return owner->canAddOutput(c->getBaseConnectable(true).lock().get());
    }

    void connect(bool type,Connectable * c) {
        auto owner = getBaseConnectable(type).lock();
        if(!owner) return;

        if (type) return owner->addInput(c->getBaseConnectable(false).lock().get());
        else return owner->addOutput(c->getBaseConnectable(true).lock().get());
    }

    void disconnect(bool type,Connectable * c) {
        auto owner = getBaseConnectable(type).lock();
        if(!owner) return;

        if (type) return owner->delInput(c->getBaseConnectable(false).lock().get());
        else return owner->delOutput(c->getBaseConnectable(true).lock().get());

//        if (type) {
//            auto owner = m_owner.lock();
//            if(!owner) return ;
//            auto d = c->getBaseConnectable(!type).lock();

//            if (d) owner->disconnect(d.get());
//        } else {
////            if (c->canHandleConnection())
////                c->disconnect(!type, this);
//        }
    }

    virtual void getLinks(std::vector<LinkGui*> & links) = 0;

};

class GuiPinData : public core::InternalDataContainer::InternalData {
public:

    typedef std::shared_ptr<GuiPinData> SPtr;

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
        return m_in->internalData().get<PinIn>();
    }

    PinOut::SPtr getPinOut() {
        if (m_out == NULL) return NULL;
        return m_out->internalData().get<PinOut>();
    }

    inline void set_links(core::BaseConnectable* in, core::BaseConnectable* out) {
        if (in && out) {
            //if in and out are not null it's a valid connection
            //in this case we force the export of the pin
            if (in) in->internalData().get_or_create<ParamExportIn>();
            if (out) out->internalData().get_or_create<ParamExportOut>();
        }

        m_in = in;
        m_out = out;
    }

    bool isValid() { return m_in!=NULL && m_out!=NULL; }

private:
    char m_src_strenght[sizeof(ax::NodeEditor::Detail::Pin)];
    char m_dst_strenght[sizeof(ax::NodeEditor::Detail::Pin)];

    ed::LinkId m_linkID;
    core::InternalDataOwner* m_in;
    core::InternalDataOwner* m_out;
};

class ParamInPin : public NodePinGui {
public:

    typedef std::shared_ptr<ParamInPin> SPtr;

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

        PinDataIn::SPtr pin_in = owner->internalData().get_or_create<PinIn,PinDataIn>(this,m_owner_node);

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

    void update_links() {
        auto owner = m_owner.lock();
        if(!owner) return ;

        if (owner->hasInput()) {
            std::vector<core::BaseConnectable*> c;
            owner->getInput(c);
            for (unsigned i=0;i<c.size();i++) {
                m_internal_link.set_links(owner.get(),c[i]);
            }
        } else {
            m_internal_link.set_links(owner.get(),NULL);
        }

    }

    void draw_links(NodeView * n) override {
        m_internal_link.draw_link(n);
    }

    void getLinks(std::vector<LinkGui*> & links) override {
        if (m_internal_link.isValid())
            links.push_back(&m_internal_link);
    }

//    bool canConnect(bool type,Connectable * c) override {
//        auto owner = m_owner.lock();
//        if(!owner) return false;

//        if (type) return owner->canAddInput(c->getBaseConnectable(false).lock().get());
//        else return owner->canAddOutput(c->getBaseConnectable(true).lock().get());
//    }

//    void connect(bool type,Connectable * c) override {
//        if (type) {
//            auto owner = m_owner.lock();
//            if(!owner) return ;

//            auto d = c->getBaseConnectable(!type).lock();
//            if(d) owner->connect(d.get());
//        } else {
////            if (c->canHandleConnection())
////                c->connect(!type, this);
//        }
//    }

//    void disconnect(bool type,Connectable * c) {
//        if (type) {
//            auto owner = m_owner.lock();
//            if(!owner) return ;
//            auto d = c->getBaseConnectable(!type).lock();

//            if (d) owner->disconnect(d.get());
//        } else {
////            if (c->canHandleConnection())
////                c->disconnect(!type, this);
//        }
//    }

private:
    LinkGui m_internal_link;
    core::BaseParameter::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
};

class ParamOutPin : public NodePinGui {
public:

    typedef std::shared_ptr<ParamOutPin> SPtr;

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

        PinDataOut::SPtr pin_out = owner->internalData().get_or_create<PinOut,PinDataOut>(this,m_owner_node);

        ImGui::Text("%s",owner->getName().c_str());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        int alpha = INVALID_ALPHA;
        if (owner->isValid()) alpha = VALID_ALPHA;

        pin_out->draw(fw,true,alpha);

        return calc;
    }

    void update_links() {}

    void draw_links(NodeView * /*n*/) override {
//        auto owner = m_owner.lock();
//        if(!owner) return;

//        m_internal_link.set_links(owner.get(),owner->getLinked());
//        m_internal_link.draw_link(n);
    }

    void getLinks(std::vector<LinkGui*> & /*links*/) override {
//        links.push_back(&m_internal_link);
    }

//    bool canConnect(bool type,Connectable * c) override {
////        if (! type) {
////            auto owner = m_owner.lock();
////            if(!owner) return false;
////            return owner->canConnect(c->getTypeInfo());
////        } else {
////            return false;
////        }
//    }

//    void connect(bool /*type*/,Connectable * /*c*/) override {
////        if (! type) return;

////        auto owner = m_owner.lock();
////        if(!owner) return ;

////        auto d = c->getBaseConnectable().lock();
////        if (d) owner->connect(d.get());
//    }

//    void disconnect(bool /*type*/,Connectable * /*c*/) {
////        if (! type) return;

////        auto owner = m_owner.lock();
////        if(!owner) return ;

////        auto d = c->getBaseConnectable().lock();
////        if (d) owner->disconnect(d.get());
//    }

private:
//    LinkGui m_internal_link;
    core::BaseParameter::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
};

class DataLinkInOutPin : public NodePinGui {
public:

    typedef std::shared_ptr<DataLinkInOutPin> SPtr;

    DataLinkInOutPin(core::BaseDataLinkInOut::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()) {}

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        PinIn::SPtr pin_in = owner->internalData().get_or_create<PinIn>(this,m_owner_node);
        PinDataOut::SPtr pin_out = owner->internalData().get_or_create<PinOut,PinDataOut>(this,m_owner_node);

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

//        int alpha = INVALID_ALPHA;
//        if (owner->isConnected() && owner->getLinked()->isValid()) alpha = VALID_ALPHA;
        bool isConnected = owner->isConnected();

        float posX = ImGui::GetCursorPosX();
        if (!isConnected) pin_in->draw(fw,false,INVALID_ALPHA);
        else if (owner->isLocalValid()) pin_in->draw(fw,true,VALID_ALPHA);
        else pin_in->draw(fw,owner->isConnected(),INVALID_ALPHA);

        ImGui::SameLine(0);


        ImGui::SetCursorPosX(posX + (size - calc) * 0.5);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        ImGui::Text("%s",owner->getName().c_str());
        ImGui::SameLine(0);

        ImGui::SetCursorPosY(initY);
        ImGui::SetCursorPosX(posX + size - 25);

        if (owner->isLocalValid()) pin_out->draw(fw,true,INVALID_ALPHA);
        else pin_out->draw(fw,true,VALID_ALPHA);

        return calc;
    }

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable::WPtr getBaseConnectable(bool /*type*/) override {
        return m_owner;
    }

//    bool canConnect(bool type, Connectable * c) override {
//        if (type) {
//            auto owner = m_owner.lock();
//            if(!owner) return false;
//            return owner->canConnect(c->getTypeInfo());
//        } else {
//            return false;
//        }
//    }

//    void connect(bool type, Connectable * c) override {
//        if (type) {
//            auto owner = m_owner.lock();
//            if(!owner) return ;

//            auto d = c->getBaseConnectable(!type).lock();
//            if(d) owner->connect(d.get());
//        } else {
////            if (c->canHandleConnection())
////                c->connect(!type, this);
//        }
//    }

//    void disconnect(bool type, Connectable * c) {
//        if (type) {
//            auto owner = m_owner.lock();
//            if(!owner) return ;
//            auto d = c->getBaseConnectable(!type).lock();

//            if (d) owner->disconnect(d.get());
//        } else {
////            if (c->canHandleConnection())
////                c->disconnect(!type, this);
//        }
//    }

    void update_links() {
        auto owner = m_owner.lock();
        if(!owner) return ;

        m_internal_link.set_links(owner.get(),owner->getLinked());
    }

    void draw_links(NodeView * n) override {
        m_internal_link.draw_link(n);
    }

    void getLinks(std::vector<LinkGui*> & links) override {
        if (m_internal_link.isValid())
            links.push_back(&m_internal_link);
    }

private:
    LinkGui m_internal_link;
    core::BaseDataLinkInOut::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
};

class DataLinkInPin : public NodePinGui {
public:

    typedef std::shared_ptr<DataLinkInPin> SPtr;

    DataLinkInPin(core::BaseDataLinkIn::SPtr l,BaseNodeGui * o)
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

        PinIn::SPtr pin_in = owner->internalData().get_or_create<PinIn>(this,m_owner_node);

        bool connected = owner->isConnected();
        int alpha = INVALID_ALPHA;
        if (connected && owner->getLinked()->isValid()) alpha = VALID_ALPHA;
        pin_in->draw(fw,owner->isConnected(),alpha);

        ImGui::SameLine(0);
        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);


        ImGui::Text("%s",owner->getName().c_str());

        return calc;
    }

    void update_links() {
        auto owner = m_owner.lock();
        if(!owner) return;
        m_internal_link.set_links(owner.get(),owner->getLinked());
    }

    void draw_links(NodeView * n) override {
        m_internal_link.draw_link(n);
    }

    void getLinks(std::vector<LinkGui*> & links) override {
        if (m_internal_link.isValid())
            links.push_back(&m_internal_link);
    }

//    bool canConnect(bool type,Connectable * c) override {
//        if (! type) return false;
//        auto d = c->getBaseConnectable(false).lock();
//        if (! d) return false;
//        auto owner = m_owner.lock();
//        if(!owner) return false;
//        return owner->canConnect(c->getTypeInfo());
//    }

//    void connect(bool type,Connectable * c) override {
//        if (! type) return;

//        auto owner = m_owner.lock();
//        if(!owner) return ;

//        auto d = c->getBaseConnectable(false).lock();
//        if (d) owner->connect(d.get());
//    }

//    void disconnect(bool type,Connectable * c) {
//        if (! type) return;

//        auto owner = m_owner.lock();
//        if(!owner) return ;

//        auto d = c->getBaseConnectable(false).lock();
//        if (d) owner->disconnect(d.get());
//    }

private:
    LinkGui m_internal_link;
    core::BaseDataLinkIn::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
};

class DataLinkOutPin : public NodePinGui {
public:

    typedef std::shared_ptr<DataLinkOutPin> SPtr;

    DataLinkOutPin(core::BaseDataLinkOut::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()) {}

    virtual ~DataLinkOutPin () {}

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable::WPtr getBaseConnectable(bool type) override {
        if (type) return core::BaseDataContainer::WPtr();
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

        PinOut::SPtr pin_out = owner->internalData().get_or_create<PinOut>(this,m_owner_node);

        ImGui::Text("%s",owner->getName().c_str());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        bool connected = owner->isConnected();
        int alpha = INVALID_ALPHA;
        if (connected && owner->getLinked()->isValid()) alpha = VALID_ALPHA;

        pin_out->draw(fw,connected,alpha);

        return calc;
    }

//    bool canConnect(bool type, Connectable * c) override {
//        if (type) return false;
//        auto d = c->getBaseConnectable(true).lock();
//        if (! d) return false;
//        auto owner = m_owner.lock();
//        if(!owner) return false;
//        return owner->canConnect(c->getTypeInfo());
//    }

//    void connect(bool type, Connectable * c) override {
//        if (type) return;

//        auto owner = m_owner.lock();
//        if(!owner) return ;

//        auto d = c->getBaseConnectable(true).lock();
//        if (d) owner->connect(d.get());
//    }

//    void disconnect(bool type, Connectable * c) override {
//        if (type) return;

//        auto owner = m_owner.lock();
//        if(!owner) return ;

//        auto d = c->getBaseConnectable(true).lock();
//        if (d) owner->disconnect(d.get());
//    }

    void update_links() {
        auto owner = m_owner.lock();
        if(!owner) return;

        m_internal_link.set_links(owner->getLinked(),owner.get());
    }

    void draw_links(NodeView * n) override {
        m_internal_link.draw_link(n);
    }

    void getLinks(std::vector<LinkGui*> & links) override {
        if (m_internal_link.isValid())
            links.push_back(&m_internal_link);
    }

private:
    core::BaseDataLinkOut::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
    LinkGui m_internal_link;
};

class SignalOutPin : public NodePinGui {
public:
    typedef std::shared_ptr<SignalOutPin> SPtr;

    SignalOutPin(core::BaseSignalOut::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()){}

    virtual ~SignalOutPin () {}

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - PIN_RIGHT_SHIFT);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        PinSignalOut::SPtr pin_out = owner->internalData().get_or_create<PinOut,PinSignalOut>(this,m_owner_node);

        ImGui::Text("%s",owner->getName().c_str());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        pin_out->draw(fw,true,VALID_ALPHA);

        return calc;
    }

    const std::type_info & getTypeInfo() const override { return m_type_info; }

    core::BaseConnectable::WPtr getBaseConnectable(bool type) override {
        if (type) return core::BaseConnectable::WPtr();
        else return m_owner;
    }

//    bool canConnect(bool , Connectable * ) override { return false; }

//    void connect(bool , Connectable * ) override {}

//    void disconnect(bool , Connectable * ) override {}

    void update_links() {}

    //Only pins are resposible for draw connection no data
    void draw_links(NodeView * ) override {}

    void getLinks(std::vector<LinkGui*> & ) override {}

private:
    core::BaseSignalOut::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
};

class DataListInputPin : public NodePinGui {
public:

   typedef std::shared_ptr<DataListInputPin> SPtr;

   DataListInputPin(core::BaseDataListInput::SPtr l,BaseNodeGui * o)
   : m_owner(l)
   , m_owner_node(o)
   , m_type_info(l->getTypeInfo()){}

   float draw(NodeView * fw,unsigned ) override {
       auto owner = m_owner.lock();
       if(!owner) return 0.0;

       float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

       PinList::SPtr pin_in = owner->internalData().get_or_create<PinIn,PinList>(this,m_owner_node);

       pin_in->draw(fw,owner->getLinked().size());
       ImGui::SameLine(0);


       const int s_PinIconSize = 24;
       float initY = ImGui::GetCursorPosY() ;
       ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

       ImGui::Text("%s",owner->getName().c_str());
//		ImGui::SetCursorPosY(initY);

       return calc;
   }

   const std::type_info & getTypeInfo() const override {
       return m_type_info;
   }

   core::BaseConnectable::WPtr getBaseConnectable(bool type) override {
       if (type) return m_owner;
       else return core::BaseDataContainer::WPtr();
   }

//   bool canConnect(bool type, Connectable * c) override {
//       if (!type) return false;
////       auto d = c->getBaseConnectable().lock();
////       if (! d) return false;
//       auto owner = m_owner.lock();
//       if(!owner) return false;

//       return owner->canConnect(c->getTypeInfo());
//   }

//   void connect(bool type, Connectable * c) override {
//       if (!type) return;

//       auto owner = m_owner.lock();
//       if(!owner) return ;

//       auto d = c->getBaseConnectable(false).lock();
//       if (d) owner->connect(d.get());
//   }

//   void disconnect(bool type, Connectable * c) override {
//       if (!type) return;

//       auto owner = m_owner.lock();
//       if(!owner) return ;

//       auto d = c->getBaseConnectable(false).lock();
//       if (d) owner->disconnect(d.get());
//       owner->disconnect(NULL);
//   }

   void update_links() {
       auto owner = m_owner.lock();
       if(!owner) return;

       std::set<core::BaseDataContainer*> toerase;
       for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
           if (!owner->isConnected(it->first))
               toerase.insert(it->first);
       }

       for (auto it=toerase.cbegin();it!=toerase.cend();it++) {
           m_internal_link.erase(*it);
       }

       for (auto it=owner->getLinked().cbegin();it!=owner->getLinked().cend();it++) {
           auto link = m_internal_link.find(*it);
           if (link == m_internal_link.cend()) {
               std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui());
               sptr->set_links(owner.get(),*it);
               m_internal_link[*it] = sptr;
           } else {
               link->second->set_links(owner.get(),*it);
           }
       }
   }

   void draw_links(NodeView * n) override {
       for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
           it->second->draw_link(n);
       }
   }

   void getLinks(std::vector<LinkGui*> & links) override {
       for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
           links.push_back(it->second.get());
       }
   }

private:
   core::BaseDataListInput::WPtr m_owner;
   BaseNodeGui * m_owner_node;
   const std::type_info & m_type_info;
   std::map<core::BaseDataContainer*,std::shared_ptr<LinkGui> > m_internal_link;
};

class SignalInputPin : public NodePinGui {
public:

    typedef std::shared_ptr<SignalInputPin> SPtr;

    SignalInputPin(core::BaseSignalIn::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()){}

    float draw(NodeView * fw,unsigned ) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

        PinSig::SPtr pin_in = owner->internalData().get_or_create<PinIn,PinSig>(this,m_owner_node);

        pin_in->draw(fw,owner->getLinked().size());
        ImGui::SameLine(0);


        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        ImGui::Text("%s",owner->getName().c_str());
//		ImGui::SetCursorPosY(initY);

        return calc;
    }

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable::WPtr getBaseConnectable(bool type) override {
        if (type) return m_owner;
        return core::BaseDataContainer::WPtr();
    }

//    bool canConnect(bool type, Connectable * c) override {
//        if (!type) return false;
////        auto d = c->getData().lock();
////        if (! d) return false;
//        auto owner = m_owner.lock();
//        if(!owner) return false;
//        return owner->canConnect(c->getTypeInfo());
//    }

//    void connect(bool type, Connectable * c) override {
//        if (!type) return;

//        auto owner = m_owner.lock();
//        if(!owner) return ;

//        auto d = c->getBaseConnectable(false).lock();
//        if (d) owner->connect(d.get());
//    }

//    void disconnect(bool type, Connectable * c) override {
//        if (!type) return;

//        auto owner = m_owner.lock();
//        if(!owner) return ;

//        auto d = c->getBaseConnectable(false).lock();
//        if (d) owner->disconnect(d.get());
//        else owner->disconnect(NULL);
//    }

    void update_links() {
        auto owner = m_owner.lock();
        if(!owner) return;

        std::set<core::BaseConnectable*> toerase;
        for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
            if (!owner->hasInput(it->first))
                toerase.insert(it->first);
        }

        for (auto it=toerase.cbegin();it!=toerase.cend();it++) {
            m_internal_link.erase(*it);
        }

        for (auto it=owner->getLinked().cbegin();it!=owner->getLinked().cend();it++) {
            auto link = m_internal_link.find(*it);
            if (link == m_internal_link.cend()) {
                std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui());
                sptr->set_links(owner.get(),*it);
                m_internal_link[*it] = sptr;
            } else {
                link->second->set_links(owner.get(),*it);
            }
        }
    }

    void draw_links(NodeView * n) override {
        for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
            it->second->draw_link(n);
        }
    }

    void getLinks(std::vector<LinkGui*> & links) override {
        for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
            links.push_back(it->second.get());
        }
    }

private:
    core::BaseSignalIn::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
    std::map<core::BaseConnectable*,std::shared_ptr<LinkGui> > m_internal_link;
};


}

