#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/ParamInternalData.h>

#define PIN_RIGHT_SHIFT 32

namespace assist::visual {

class NodeView;
class LinkGui;

enum PinType {
    INPUT = 0,
    OUTPUT = 1
};

class Connectable : public core::Base {
public:

    virtual core::BaseConnectable::WPtr getBaseConnectable(PinType type) = 0;

    virtual void getLinks(std::vector<LinkGui*> & links) = 0;

    bool canConnect(PinType type,Connectable * c) {
        auto owner = getBaseConnectable(type).lock();
        if(!owner) return false;

        if (type == INPUT) return owner->canAddInput(c->getBaseConnectable(OUTPUT).lock().get());
        else return owner->canAddOutput(c->getBaseConnectable(INPUT).lock().get());
    }

    void connect(PinType type,Connectable * c) {
        auto owner = getBaseConnectable(type).lock();
        if(!owner) return;

        if (type == INPUT) return owner->addInput(c->getBaseConnectable(OUTPUT).lock().get());
        else return owner->addOutput(c->getBaseConnectable(INPUT).lock().get());
    }

    void disconnect(PinType type,Connectable * c) {
        auto owner = getBaseConnectable(type).lock();
        if(!owner) return;

        if (type == INPUT) return owner->delInput(c->getBaseConnectable(OUTPUT).lock().get());
        else return owner->delOutput(c->getBaseConnectable(INPUT).lock().get());
    }

    void update_event(LinkGui * link);
};

class GuiPinData : public core::InternalDataContainer::InternalData {
public:

    typedef std::shared_ptr<GuiPinData> SPtr;

    GuiPinData(Connectable * owner,BaseNodeGui * owner_node)
    : m_ID(this)
    , m_owner(owner)
    // , m_owner_node(owner_node)
    , m_info(owner->getTypeInfo())
    {}

    virtual ~GuiPinData() {
        // ed::de
    }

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

    virtual PinType type() = 0; // true input / false output

    // inline BaseNodeGui * getOwnerNode() { return m_owner_node; }

protected:
    ed::PinId m_ID;
    Connectable * m_owner;
    // BaseNodeGui * m_owner_node;
    const std::type_info & m_info;
};

class DataSignalPinIn : public GuiPinData {
public:
    typedef std::shared_ptr<DataSignalPinIn> SPtr;
    typedef std::weak_ptr<DataSignalPinIn> WPtr;

    DataSignalPinIn(Connectable * owner,BaseNodeGui * owner_node)
    : GuiPinData(owner,owner_node) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

    PinType type() override { return INPUT; }

};

class PinIn : public GuiPinData {
public:

    typedef std::shared_ptr<PinIn> SPtr;
    typedef std::weak_ptr<PinIn> WPtr;

    PinIn(Connectable * owner,BaseNodeGui * owner_node)
    : GuiPinData(owner,owner_node) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

    PinType type() override { return INPUT; }

};

class PinOut : public GuiPinData {
public:

    typedef std::shared_ptr<PinOut> SPtr;
    typedef std::weak_ptr<PinOut> WPtr;

    PinOut(Connectable * owner,BaseNodeGui * owner_node)
    : GuiPinData(owner,owner_node) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255);

    virtual PinType type() override { return OUTPUT; }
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

class LinkGui {
public:

    typedef std::shared_ptr<LinkGui> SPtr;
    typedef std::weak_ptr<LinkGui> WPtr;

    LinkGui()
    : m_linkID(this)
    , m_in(PinIn::WPtr())
    , m_out(PinOut::WPtr())
    , m_in_flow(0)
    , m_out_flow(0) {}

    virtual ~LinkGui() {
        ed::DeleteLink(m_linkID);
    }

    void draw_link(NodeView * fw);

    inline void disconnect() {
        PinIn::SPtr pin_in = getPinIn();
        if (pin_in == NULL) return;

        PinOut::SPtr pin_out = getPinOut();
        if (pin_out == NULL) return;

        pin_out->disconnect(pin_in.get());
        pin_in->disconnect(pin_out.get());
    }


    PinIn::SPtr getPinIn() { return m_in.lock(); }

    PinOut::SPtr getPinOut() { return m_out.lock(); }

    inline void set_links(core::BaseConnectable* in, core::BaseConnectable* out) {
        PinIn::SPtr _in = in->internalData().get<PinIn>();
        PinOut::SPtr _out = out->internalData().get<PinOut>();

        if (_in && _out &&
           (_in != getPinIn() || _out != getPinOut())) {
            //if in and out are not null it's a valid connection
            //in this case we force the export of the pin
            if (in) in->internalData().get_or_create<ParamExportIn>();
            if (out) out->internalData().get_or_create<ParamExportOut>();
        }

        m_in = _in;
        m_out = _out;
    }

    bool isValid() { return getPinIn()!=NULL && getPinOut()!=NULL; }

    ed::LinkId getId() { return m_linkID; }

    void update_in_event(unsigned ev) { m_in_flow = ev; }

    void update_out_event(unsigned ev) { m_out_flow = ev; }

private:
    char m_src_strenght[sizeof(ax::NodeEditor::Detail::Pin)];
    char m_dst_strenght[sizeof(ax::NodeEditor::Detail::Pin)];

    ed::LinkId m_linkID;
    PinIn::WPtr m_in;
    PinOut::WPtr m_out;
    unsigned m_in_flow;
    unsigned m_out_flow;
};

class NodePinGui : public core::InternalDataContainer::InternalData, public virtual Connectable {
public :

    typedef std::shared_ptr<NodePinGui> SPtr;

    virtual ~NodePinGui() {}

    virtual float draw(NodeView * ,unsigned ) = 0;

    void update_links() {
        core::BaseConnectable::SPtr c_in = getBaseConnectable(INPUT).lock();
        if (c_in != NULL) {
            std::vector<core::BaseConnectable *> in;
            c_in->getInputs(in);
            c_in->getOutputs(in);

            std::vector<core::BaseConnectable *> toerase_in;
            for (auto it=m_internal_link_in.cbegin();it!=m_internal_link_in.cend();it++) {
                if (!isInVector(it->first,in))
                     toerase_in.push_back(it->first);
            }
            for (auto it=toerase_in.cbegin();it!=toerase_in.cend();it++) {
                m_internal_link_in.erase(*it);
            }

            for (auto it=in.cbegin();it!=in.cend();it++) {
                auto link = m_internal_link_in.find(*it);
                if (link == m_internal_link_in.cend()) {
                    std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui());
                    sptr->set_links(c_in.get(),*it);
                    m_internal_link_in[*it] = sptr;
                } else {
                    link->second->set_links(c_in.get(),*it);
                }
            }
        }

        core::BaseConnectable::SPtr c_out = getBaseConnectable(OUTPUT).lock();
        if (c_out != NULL) {
            std::vector<core::BaseConnectable *> out;
            c_out->getInputs(out);
            c_out->getOutputs(out);

            std::vector<core::BaseConnectable *> toerase_out;
            for (auto it=m_internal_link_out.cbegin();it!=m_internal_link_out.cend();it++) {
                if (!isInVector(c_out.get(),out))
                    toerase_out.push_back(it->first);
            }
            for (auto it=toerase_out.cbegin();it!=toerase_out.cend();it++) {
                m_internal_link_out.erase(*it);
            }

            for (auto it=out.cbegin();it!=out.cend();it++) {
                auto link = m_internal_link_out.find(*it);
                if (link == m_internal_link_out.cend()) {
                    std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui());
                    sptr->set_links(*it,c_out.get());
                    m_internal_link_out[*it] = sptr;
                } else {
                    link->second->set_links(*it,c_out.get());
                }
            }
        }
    }

    void draw_links(NodeView * n) {
        for (auto it=m_internal_link_in.cbegin();it!=m_internal_link_in.cend();it++) {
            it->second->draw_link(n);
        }
        for (auto it=m_internal_link_out.cbegin();it!=m_internal_link_out.cend();it++) {
            it->second->draw_link(n);
        }
    }

    void getLinks(std::vector<LinkGui*> & links) {
        for (auto it=m_internal_link_in.cbegin();it!=m_internal_link_in.cend();it++) {
            links.push_back(it->second.get());
        }
        for (auto it=m_internal_link_out.cbegin();it!=m_internal_link_out.cend();it++) {
            links.push_back(it->second.get());
        }
    }

    virtual std::string getInternalDataName() { return "NodePinGui"; }


private:
    std::map<core::BaseConnectable*, LinkGui::SPtr > m_internal_link_in;
    std::map<core::BaseConnectable*, LinkGui::SPtr > m_internal_link_out;

   inline bool isInVector(const core::BaseConnectable * c,const std::vector<core::BaseConnectable *> & vec) {
       for (unsigned i=0;i<vec.size();i++) {
           if (vec[i] == c) return true;
       }
       return false;
   }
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

    core::BaseConnectable::WPtr getBaseConnectable(PinType type) override {
        if (type) return m_owner;
        else return core::BaseConnectable::WPtr();
    }

    float draw(NodeView * fw,unsigned ) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        if (! owner->internalData().has<ParamExportIn>()) return 0.0;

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

private:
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

    core::BaseConnectable::WPtr getBaseConnectable(PinType type) override {
        if (type) return core::BaseConnectable::WPtr();
        else return m_owner;
    }

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        if (! owner->internalData().has<ParamExportOut>()) return 0.0;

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

private:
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

        float calc = 0.0;

        float posX = ImGui::GetCursorPosX();

        if (! owner->internalData().has<LinkHideIn>()) {
            PinIn::SPtr pin_in = owner->internalData().get_or_create<PinIn>(this,m_owner_node);
            calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

    //        int alpha = INVALID_ALPHA;
    //        if (owner->isConnected() && owner->getLinked()->isValid()) alpha = VALID_ALPHA;
            bool isConnected = owner->hasInput();

            if (!isConnected) pin_in->draw(fw,false,INVALID_ALPHA);
            else if (owner->isLocalValid()) pin_in->draw(fw,true,VALID_ALPHA);
            else pin_in->draw(fw,isConnected,INVALID_ALPHA);


            if (! owner->internalData().has<LinkHideOut>()) ImGui::SameLine(0);
        }

        if (! owner->internalData().has<LinkHideOut>()) {
            calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

            PinDataOut::SPtr pin_out = owner->internalData().get_or_create<PinOut,PinDataOut>(this,m_owner_node);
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
        }

        return calc;
    }

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable::WPtr getBaseConnectable(PinType /*type*/) override {
        return m_owner;
    }

private:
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

    core::BaseConnectable::WPtr getBaseConnectable(PinType type) override {
        if (type) return m_owner;
        else return core::BaseConnectable::WPtr();
    }

    float draw(NodeView * fw,unsigned ) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        if (owner->internalData().has<LinkHideIn>()) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

        PinIn::SPtr pin_in = owner->internalData().get_or_create<PinIn>(this,m_owner_node);

        bool connected = owner->hasInput();
        int alpha = INVALID_ALPHA;
        if (connected && owner->getLinked()->isValid()) alpha = VALID_ALPHA;
        pin_in->draw(fw,connected,alpha);

        ImGui::SameLine(0);
        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);


        ImGui::Text("%s",owner->getName().c_str());

        return calc;
    }

private:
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

    core::BaseConnectable::WPtr getBaseConnectable(PinType type) override {
        if (type) return core::BaseDataContainer::WPtr();
        else return m_owner;
    }

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        if (owner->internalData().has<LinkHideOut>()) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - PIN_RIGHT_SHIFT);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        PinOut::SPtr pin_out = owner->internalData().get_or_create<PinOut>(this,m_owner_node);

        ImGui::Text("%s",owner->getName().c_str());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        bool connected = owner->hasOutput();
        int alpha = INVALID_ALPHA;
        if (connected && owner->getLinked()->isValid()) alpha = VALID_ALPHA;
        pin_out->draw(fw,connected,alpha);

        return calc;
    }


private:
    core::BaseDataLinkOut::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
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

        if (owner->internalData().has<LinkHideOut>()) return 0.0;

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

    core::BaseConnectable::WPtr getBaseConnectable(PinType type) override {
        if (type == INPUT) return core::BaseConnectable::WPtr();
        else return m_owner;
    }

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

       if (owner->internalData().has<LinkHideIn>()) return 0.0;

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

   core::BaseConnectable::WPtr getBaseConnectable(PinType type) override {
       if (type == INPUT) return m_owner;
       else return core::BaseDataContainer::WPtr();
   }

private:
   core::BaseDataListInput::WPtr m_owner;
   BaseNodeGui * m_owner_node;
   const std::type_info & m_type_info;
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

        if (owner->internalData().has<LinkHideIn>()) return 0.0;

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

    core::BaseConnectable::WPtr getBaseConnectable(PinType type) override {
        if (type == INPUT) return m_owner;
        return core::BaseDataContainer::WPtr();
    }

private:
    core::BaseSignalIn::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
};


}

