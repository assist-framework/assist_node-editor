#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <assist/visual/Utils.h>

#define PIN_RIGHT_SHIFT 32

namespace assist::visual {

class NodeView;
class LinkGui;

enum PinType {
    INPUT = 0,
    OUTPUT = 1
};

class ConnectablePin : public core::Base {
public:

    virtual core::BaseConnectable * getBaseConnectable(PinType type) = 0;

    virtual const char * getName() = 0;

    bool canConnect(PinType type,ConnectablePin * c) {
        auto owner = getBaseConnectable(type);
        if(!owner) return false;

        if (type == INPUT) return owner->canAddInput(c->getBaseConnectable(OUTPUT));
        else return owner->canAddOutput(c->getBaseConnectable(INPUT));
    }

    void connect(PinType type,ConnectablePin * c) {
        auto owner = getBaseConnectable(type);
        if(!owner) return;

        if (type == INPUT) return owner->addInput(c->getBaseConnectable(OUTPUT));
        else return owner->addOutput(c->getBaseConnectable(INPUT));
    }

    void disconnect(PinType type,ConnectablePin * c) {
        auto owner = getBaseConnectable(type);
        if(!owner) return;

        if (type == INPUT) return owner->delInput(c->getBaseConnectable(OUTPUT));
        else return owner->delOutput(c->getBaseConnectable(INPUT));
    }

};

class GuiPinData {
public:

    GuiPinData(ConnectablePin * owner)
    : m_ID(this)
    , m_owner(owner)
    , m_info(owner->getTypeInfo())
    {}

    virtual ~GuiPinData() {
        m_ID = ed::PinId::Invalid;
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

    inline ConnectablePin * getOwner() { return m_owner; }

    virtual PinType type() = 0; // true input / false output

    // inline BaseNodeGui * getOwnerNode() { return m_owner_node; }

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover);

    virtual void menuAction(NodeView * ) {}

    virtual void doubleClickAction(NodeView * ) {}

protected:
    ed::PinId m_ID;
    ConnectablePin * m_owner;
    // BaseNodeGui * m_owner_node;
    const std::type_info & m_info;
};

class DataSignalPinIn : public GuiPinData {
public:

    DataSignalPinIn(ConnectablePin * owner)
    : GuiPinData(owner) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

    PinType type() override { return INPUT; }

};

class PinIn : public GuiPinData {
public:

    PinIn(ConnectablePin * owner)
    : GuiPinData(owner) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

    PinType type() override { return INPUT; }

};

class PinOut : public GuiPinData {
public:

    PinOut(ConnectablePin * owner)
    : GuiPinData(owner) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

    virtual PinType type() override { return OUTPUT; }
};

class PinDataIn : public PinIn {
public:

    PinDataIn(ConnectablePin * owner)
    : PinIn(owner) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

};

class PinDataOut : public PinOut {
public:

    PinDataOut(ConnectablePin * owner)
    : PinOut(owner) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

    virtual void doubleClickAction(NodeView * ) override {
        visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
        if (mw) {
            core::BaseConnectable * c = m_owner->getBaseConnectable(type());
            mw->addPopupWidget([c]() {
                auto connectable = c;
                if (!connectable) return false;

                auto widget = visual::get_widget(connectable);
                if (widget) widget->draw();
                return true;
            },c->getName());
        }
    }

    virtual void menuAction(NodeView * ) override {
        auto c = m_owner->getBaseConnectable(type());
        if (c==NULL) return;

        if (ImGui::BeginPopup("Pin Menu")) {
            ImGui::Text("%s",m_owner->getName());
            ImGui::Separator();

            auto widget = get_widget(c);
            if (widget) widget->draw();

            ImGui::EndPopup();
        }
        // if (ImGui::BeginPopup("Pin Menu")) {
        // ImGui::Text("%s",c->getName().c_str());
        // ImGui::Separator();

        // w->draw_widget(0,0);

        // ImGui::EndPopup();
        // }
    }

};

class PinSignalOut : public PinOut {
public:

    PinSignalOut(ConnectablePin * owner)
    : PinOut(owner) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

};

class PinSig : public PinIn {
public:


    PinSig(ConnectablePin * owner)
    : PinIn(owner) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

};

class PinList : public PinIn {
public:

    PinList(ConnectablePin * owner)
    : PinIn(owner) {}

    virtual void draw(NodeView * fw, bool callBack = true, int alpha = 255) override;

};

class NodePinGui;

class LinkGui {
public:

    typedef std::shared_ptr<LinkGui> SPtr;
    typedef std::weak_ptr<LinkGui> WPtr;

    LinkGui(std::weak_ptr<NodePinGui> in,std::weak_ptr<NodePinGui> out)
    : m_linkID(this)
    , m_pinIn(in)
    , m_pinOut(out)
    {}

    virtual ~LinkGui() {
        ed::DeleteLink(m_linkID);
    }

    void draw_link(NodeView * fw);

    void disconnect();

    ed::LinkId getId() { return m_linkID; }

    std::weak_ptr<NodePinGui> getPinIn() { return m_pinIn; }

    std::weak_ptr<NodePinGui> getPinOut() { return m_pinOut; }

private:
    ed::LinkId m_linkID;
    std::weak_ptr<NodePinGui> m_pinIn;
    std::weak_ptr<NodePinGui> m_pinOut;
    unsigned m_in_flow;
    unsigned m_out_flow;
};

class NodePinGui : public core::InternalData, public virtual ConnectablePin {
public :

    typedef std::shared_ptr<NodePinGui> SPtr;
    typedef std::weak_ptr<NodePinGui> WPtr;

    virtual float draw(NodeView * ,unsigned sz) = 0;

    void update_links() {
        core::BaseConnectable * c_in = getBaseConnectable(INPUT);
        if (c_in != NULL) {
            auto & in = c_in->getInputs();

            std::vector<core::BaseConnectable *> toerase_in;
            for (auto it=m_internal_link_in.cbegin();it!=m_internal_link_in.cend();it++) {
                if (!isInSet(it->first,in))
                     toerase_in.push_back(it->first);
            }

            for (auto it=toerase_in.cbegin();it!=toerase_in.cend();it++) {
                m_internal_link_in.erase(*it);
            }

            for (auto it=in.cbegin();it!=in.cend();it++) {
                auto link = m_internal_link_in.find(*it);
                if (link == m_internal_link_in.cend()) {
                    auto win = c_in->internalData().get<NodePinGui>();
                    auto wout = (*it)->internalData().get<NodePinGui>();

                    if (win != NULL && wout != NULL) {
                        std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui(win,wout));
                        m_internal_link_in[*it] = sptr;
                    }
                }
            }
        }

        core::BaseConnectable * c_out = getBaseConnectable(OUTPUT);
        if (c_out != NULL) {
            auto & out = c_out->getOutputs();

            std::vector<core::BaseConnectable *> toerase_out;
            for (auto it=m_internal_link_out.cbegin();it!=m_internal_link_out.cend();it++) {
                if (!isInSet(it->first,out)) {
                    toerase_out.push_back(it->first);
                }
            }

            for (auto it=toerase_out.cbegin();it!=toerase_out.cend();it++) {
                m_internal_link_out.erase(*it);
            }

            for (auto it=out.cbegin();it!=out.cend();it++) {
                auto link = m_internal_link_out.find(*it);
                if (link == m_internal_link_out.cend()) {
                    auto win = (*it)->internalData().get<NodePinGui>();
                    auto wout = c_out->internalData().get<NodePinGui>();

                    if (win != NULL && wout != NULL) {
                        std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui(win,wout));
                        m_internal_link_out[*it] = sptr;
                    }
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

    std::string getInternalDataName() { return core::helper::NameDecoder::decodeClassName(typeid(*this)); }

    virtual GuiPinData * getPinDataIn() = 0;

    virtual GuiPinData * getPinDataOut() = 0;

    const std::map<core::BaseConnectable*, LinkGui::SPtr > & getInputLinks() { return m_internal_link_in; }

    const std::map<core::BaseConnectable*, LinkGui::SPtr > & getOutputLinks() { return m_internal_link_out; }

private:
    std::map<core::BaseConnectable*, LinkGui::SPtr > m_internal_link_in;
    std::map<core::BaseConnectable*, LinkGui::SPtr > m_internal_link_out;

    bool isInSet(core::BaseConnectable* c,std::set<core::BaseConnectable*> s) {
        for (auto it=s.cbegin();it!=s.cend();it++) {
            if (*it == c) return true;
        }
        return false;
    }
};

class DataOutPin : public NodePinGui {
public:

    typedef std::shared_ptr<DataOutPin> SPtr;

    DataOutPin(core::BaseDataOut * l)
    : m_owner(l)
    , m_type_info(l->getTypeInfo())
    , m_pin_out(this)
    {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable * getBaseConnectable(PinType /*type*/) override {
        return m_owner;
    }

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - PIN_RIGHT_SHIFT);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        int alpha = INVALID_ALPHA;
        if (owner->isValid()) alpha = VALID_ALPHA;

        m_pin_out.draw(fw,true,alpha);

        return calc;
    }

    GuiPinData * getPinDataIn() override { return NULL; }

    GuiPinData * getPinDataOut() override { return &m_pin_out; }

private:
    core::BaseDataOut * m_owner;
    const std::type_info & m_type_info;
    PinDataOut m_pin_out;
};

class DataLinkInOutPin : public NodePinGui {
public:

    typedef std::shared_ptr<DataLinkInOutPin> SPtr;

    DataLinkInOutPin(core::BaseDataLinkInOut * l)
    : m_owner(l)
    , m_type_info(l->getTypeInfo())
    , m_pin_in(this)
    , m_pin_out(this)
    {}

    const char * getName() override { return m_owner->getName(); }

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float posX = ImGui::GetCursorPosX();

        bool isConnected = owner->hasInput();

        if (!isConnected) m_pin_in.draw(fw,false,INVALID_ALPHA);
        else if (owner->isLocalValid()) m_pin_in.draw(fw,true,VALID_ALPHA);
        else m_pin_in.draw(fw,isConnected,INVALID_ALPHA);

        ImGui::SameLine(0);
        float calc = ImGui::CalcTextSize(owner->getName()).x;

        ImGui::SetCursorPosX(posX + (size - calc) * 0.5);
        ImGui::Text("%s",owner->getName());


        ImGui::SameLine(0);
        ImGui::SetCursorPosX(posX + size - 25);
        if (owner->isLocalValid()) m_pin_out.draw(fw,true,INVALID_ALPHA);
        else m_pin_out.draw(fw,true,VALID_ALPHA);

        return calc;
    }

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable * getBaseConnectable(PinType /*type*/) override {
        return m_owner;
    }

    GuiPinData * getPinDataIn() override { return &m_pin_in; }

    GuiPinData * getPinDataOut() override { return &m_pin_out; }

private:
    core::BaseDataLinkInOut * m_owner;
    const std::type_info & m_type_info;
    PinIn m_pin_in;
    PinDataOut m_pin_out;
};

class DataLinkInPin : public NodePinGui {
public:

    typedef std::shared_ptr<DataLinkInPin> SPtr;

    DataLinkInPin(core::BaseDataLinkIn * l)
    : m_owner(l)
    , m_type_info(l->getTypeInfo())
    , m_pin_in(this)
    {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable * getBaseConnectable(PinType type) override {
        if (type == INPUT) return m_owner;
        else return NULL;
    }

    float draw(NodeView * fw,unsigned ) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;

        bool connected = owner->hasInput();
        int alpha = INVALID_ALPHA;
        if (connected && owner->getLinked()->isValid()) alpha = VALID_ALPHA;
        m_pin_in.draw(fw,connected,alpha);

        ImGui::SameLine(0);
        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());

        return calc;
    }

    GuiPinData * getPinDataIn() override { return &m_pin_in; }

    GuiPinData * getPinDataOut() override { return NULL; }

private:
    core::BaseDataLinkIn * m_owner;
    const std::type_info & m_type_info;
    PinIn m_pin_in;
};

class DataLinkOutPin : public NodePinGui {
public:

    typedef std::shared_ptr<DataLinkOutPin> SPtr;

    DataLinkOutPin(core::BaseDataLinkOut *  l)
    : m_owner(l)
    , m_type_info(l->getTypeInfo())
    , m_pin_out(this)
    {}

    virtual ~DataLinkOutPin () {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable *  getBaseConnectable(PinType type) override {
        if (type == OUTPUT) return m_owner;
        else return NULL;
    }

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - PIN_RIGHT_SHIFT);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        bool connected = owner->hasOutput();
        int alpha = INVALID_ALPHA;
        if (connected && owner->getLinked()->isValid()) alpha = VALID_ALPHA;
        m_pin_out.draw(fw,connected,alpha);

        return calc;
    }


    GuiPinData * getPinDataIn() override { return NULL; }

    GuiPinData * getPinDataOut() override { return &m_pin_out; }

private:
    core::BaseDataLinkOut * m_owner;
    const std::type_info & m_type_info;
    PinOut m_pin_out;
};

class SignalOutPin : public NodePinGui {
public:
    typedef std::shared_ptr<SignalOutPin> SPtr;

    SignalOutPin(core::BaseSignalOut * l)
    : m_owner(l)
    , m_type_info(l->getTypeInfo())
    , m_pin_out(this)
    {}

    const char * getName() override { return m_owner->getName(); }

    virtual ~SignalOutPin () {}

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x + PIN_RIGHT_SHIFT;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        m_pin_out.draw(fw,true,VALID_ALPHA);

        return calc;
    }

    const std::type_info & getTypeInfo() const override { return m_type_info; }

    core::BaseConnectable * getBaseConnectable(PinType type) override {
        if (type == INPUT) return NULL;
        else return m_owner;
    }

    GuiPinData * getPinDataIn() override { return NULL; }

    GuiPinData * getPinDataOut() override { return &m_pin_out; }

private:
    core::BaseSignalOut * m_owner;
    const std::type_info & m_type_info;
    PinSignalOut m_pin_out;
};

class DataListInputPin : public NodePinGui {
public:

   typedef std::shared_ptr<DataListInputPin> SPtr;

   DataListInputPin(core::BaseDataListInput * l)
   : m_owner(l)
   , m_type_info(l->getTypeInfo())
   , m_pin_in(this)
   {}

   const char * getName() override { return m_owner->getName(); }

   float draw(NodeView * fw,unsigned) override {
       auto owner = m_owner;
       if(!owner) return 0.0;

       float calc = ImGui::CalcTextSize(owner->getName()).x;

       m_pin_in.draw(fw,owner->getLinked().size());
       ImGui::SameLine(0);


       const int s_PinIconSize = 24;
       float initY = ImGui::GetCursorPosY() ;
       ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName()).y)/2);

       ImGui::Text("%s",owner->getName());
//		ImGui::SetCursorPosY(initY);

       return calc;
   }

   const std::type_info & getTypeInfo() const override {
       return m_type_info;
   }

   core::BaseConnectable * getBaseConnectable(PinType type) override {
       if (type == INPUT) return m_owner;
       else return NULL;
   }

   GuiPinData * getPinDataIn() override { return &m_pin_in; }

   GuiPinData * getPinDataOut() override { return NULL; }

private:
   core::BaseDataListInput * m_owner;
   const std::type_info & m_type_info;
   PinList m_pin_in;
};

class DataTaskPinGui : public NodePinGui {
public:
    DataTaskPinGui(core::BaseLocalTask * t)
    : m_task(t)
    , m_sig(this) {}

    GuiPinData * getPinDataIn() { return &m_sig; }

    GuiPinData * getPinDataOut() { return NULL; }

    const char * getName() override { return m_task->getName(); }

    core::BaseConnectable * getBaseConnectable(PinType type) override {
        return NULL;
    }

    float draw(NodeView * fw,unsigned size) override {
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(size/* - size_padding_x()*/, 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);


        float posX = ImGui::GetCursorPosX();

        m_sig.draw(fw,m_task->isValid());
        ImGui::SameLine(0);

        double name_size = ImGui::CalcTextSize(m_task->getName()).x;

        ImGuiID id = (long) m_task;
        ImGui::PushID(id);

        // ImGui::Text("%s",m_task->getName());

        bool selected = false;
        // ImGui::SetCursorPosX(posc.x);
        ImGui::SetCursorPosX(posX + 30 + (size - name_size) * 0.5);
        ImGui::Selectable("",&selected, 0, ImVec2(name_size,0));
        ImGui::SameLine();
        // if (ImGui::IsItemHovered()) m_task_hovered = task;
        // ImGui::SetCursorPosX(posX);

        ImGui::SetCursorPosX(posX + 30 +(size - name_size) * 0.5);
        if (m_task->isValid()) ImGui::TextColored(ImVec4(0,250,0,255), "%s", m_task->getName());
        else ImGui::TextColored(ImVec4(250,0,0,255), "%s", m_task->getName());
        ImGui::PopID();



        return name_size + 30;
    }

    const std::type_info & getTypeInfo() const override { return m_task->getTypeInfo(); }

private:
    core::BaseLocalTask * m_task;
    PinSig m_sig;
};


// class SignalInputPin : public NodePinGui {
// public:

//     typedef std::shared_ptr<SignalInputPin> SPtr;

//     SignalInputPin(core::BaseSignalIn * l)
//     : m_owner(l)
//     , m_type_info(l->getTypeInfo())
//     , m_pin_in(this)
//     {}

//     const char * getName() override { return m_owner->getName(); }

//     float draw(NodeView * fw,unsigned ) override {
//         auto owner = m_owner;
//         if(!owner) return 0.0;

//         float calc = ImGui::CalcTextSize(owner->getName()).x;

//         m_pin_in.draw(fw,owner->getLinked().size());
//         ImGui::SameLine(0);


//         const int s_PinIconSize = 24;
//         float initY = ImGui::GetCursorPosY() ;
//         ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName()).y)/2);

//         ImGui::Text("%s",owner->getName());
// //		ImGui::SetCursorPosY(initY);

//         return calc;
//     }

//     const std::type_info & getTypeInfo() const override {
//         return m_type_info;
//     }

//     core::BaseConnectable * getBaseConnectable(PinType type) override {
//         if (type == INPUT) return m_owner;
//         return NULL;
//     }

//     GuiPinData * getPinDataIn() override { return &m_pin_in; }

//     GuiPinData * getPinDataOut() override { return NULL; }

// private:
//     // core::BaseSignalIn * m_owner;
//     const std::type_info & m_type_info;
//     PinSig m_pin_in;
// };





class GroupPinIn : public GuiPinData {
public:

    GroupPinIn(ConnectablePin * c)
    : GuiPinData(c)
    , m_hide_all(true) {}

    void draw(NodeView * /*fw*/, bool /*callBack*/ = true, int alpha = 255) override {
        ed::BeginPin(m_ID, ed::PinKind::Input);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::RoundSquare;

        const int s_PinIconSize = 24;
        ImColor color(255,0,255,alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, m_hide_all, color, ImColor(32, 32, 32, 255));

        ed::EndPin();
    }

    float draw_child_pins(NodeView * fw,float x,float y,float /*sz*/) {
        ImGui::SetCursorPosX(x);
        ImGui::SetCursorPosY(y);
        draw(fw);

        if (m_hide_all) {
            for (auto it=m_pins.cbegin();it!=m_pins.cend();it++) {
                ImGui::SetCursorPosX(x+10);
                ImGui::SetCursorPosY(y+12);

                ed::BeginPin((*it)->getPinDataIn()->getId(), ed::PinKind::Input);
                ImGui::Dummy(ImVec2(1,1));
                ed::EndPin();
            }
            ImGui::SetCursorPosY(y);
            ImGui::Dummy(ImVec2(0,24));
            return 0.0;
        } else {
            float sz_in=0;
            for (auto it=m_pins.cbegin();it!=m_pins.cend();it++) {
                float name_size = ImGui::CalcTextSize((*it)->getName()).x;

                ImGui::SetCursorPosX(x);
                (*it)->getPinDataIn()->draw(fw);
                ImGui::SameLine();
                ImGui::Text("%s",(*it)->getName());

                sz_in=std::max(sz_in,name_size+40);
            }
            return sz_in;
        }
    }

    virtual void menuAction(NodeView * ) override {
        if (ImGui::BeginPopup("Pin Menu")) {
            if (m_hide_all) {
                if (ImGui::Button("Hide")) {
                    m_hide_all = false;
                    ImGui::CloseCurrentPopup();
                }
            } else {
                if (ImGui::Button("Show")) {
                    m_hide_all = true;
                    ImGui::CloseCurrentPopup();
                }
            }

            ImGui::EndPopup();
        }
    }

    void clear_pins() {
        m_pins.clear();
    }

    void insert(NodePinGui* p) {
        m_pins.insert(p);
    }

    bool empty() const {
        return m_pins.empty();
    }

    PinType type() override { return INPUT; }

    void doubleClickAction(NodeView * ) override {
        m_hide_all = !m_hide_all;
    }

private:
    std::set<NodePinGui*> m_pins;
    bool m_hide_all;
};

class GroupPinOut : public GuiPinData {
public:

    GroupPinOut(ConnectablePin * c)
    : GuiPinData(c)
    , m_hide_all(true) {}

    void draw(NodeView * /*fw*/, bool /*callBack*/ = true, int alpha = 255) override {
        ed::BeginPin(m_ID, ed::PinKind::Output);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::RoundSquare;

        const int s_PinIconSize = 24;
        ImColor color(255,0,255,alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, m_hide_all, color, ImColor(32, 32, 32, 255));

        ed::EndPin();

    }

    float draw_child_pins(NodeView * fw,float x,float y,float sz) {
        ImGui::SetCursorPosX(x + sz - 40);
        ImGui::SetCursorPosY(y);
        draw(fw);

        if (m_hide_all) {
            for (auto it=m_pins.cbegin();it!=m_pins.cend();it++) {
                ImGui::SetCursorPosX(x + sz - 30);
                ImGui::SetCursorPosY(y+12);
                ed::BeginPin((*it)->getPinDataOut()->getId(), ed::PinKind::Output);
                ImGui::Dummy(ImVec2(1,1));
                ed::EndPin();
            }
            ImGui::SetCursorPosY(y);
            ImGui::Dummy(ImVec2(0,24));
            return 0.0;
        } else {
            float sz_out=0;
            for (auto it=m_pins.cbegin();it!=m_pins.cend();it++) {
                float name_size = ImGui::CalcTextSize((*it)->getName()).x;

                ImGui::SetCursorPosX(x + sz - name_size - 40);
                ImGui::Text("%s",(*it)->getName());
                ImGui::SameLine();
                (*it)->getPinDataOut()->draw(fw);

                sz_out=std::max(sz_out,name_size+40);
            }
            return sz_out;
        }
    }

    virtual void menuAction(NodeView * ) override {
        if (ImGui::BeginPopup("Pin Menu")) {

            if (m_hide_all) {
                if (ImGui::Button("Hide")) m_hide_all = false;
            } else {
                if (ImGui::Button("Show")) m_hide_all = true;
            }

            ImGui::EndPopup();
        }
    }

    void clear_pins() {
        m_pins.clear();
    }

    void insert(NodePinGui* p) {
        m_pins.insert(p);
    }

    bool empty() const {
        return m_pins.empty();
    }

    PinType type() override { return OUTPUT; }

    void doubleClickAction(NodeView * ) override {
        m_hide_all = !m_hide_all;
    }

private:
    std::set<NodePinGui*> m_pins;
    bool m_hide_all;
};

class GroupNodePinGui : public NodePinGui {
public:

    GroupNodePinGui()
        : m_pin_in(this)
        , m_pin_out(this) {}

    float draw(NodeView * fw,const char * name,unsigned sz) {
        if (empty()) return 0.0;

        auto posc = ImGui::GetCursorPos();

        float name_size = ImGui::CalcTextSize(name).x;
        ImGui::SetCursorPosX(posc.x + (sz - name_size) * 0.5);
        ImGui::SetCursorPosY(posc.y + 5);
        ImGui::Text("%s",name);

        //fake visible pins
        float sz_in = 0.0;
        if (!m_pin_in.empty()) {
            sz_in = m_pin_in.draw_child_pins(fw,posc.x,posc.y,sz);
        }
        float py_in = ImGui::GetCursorPosY();

        float sz_out = 0.0;
        if (!m_pin_out.empty()) {
            sz_out = m_pin_out.draw_child_pins(fw,posc.x,posc.y,sz);
        }
        float py_out = ImGui::GetCursorPosY();

        ImGui::SetCursorPosY(std::max(py_in,py_out));
        ImGui::Dummy(ImVec2(0,0));

        return std::max(sz_in+sz_out,name_size+60);
    }

    GuiPinData * getPinDataIn() override { return &m_pin_in; }

    GuiPinData * getPinDataOut() override { return &m_pin_out; }

    virtual core::BaseConnectable * getBaseConnectable(PinType /*type*/) override {
        return NULL;
    }

    const std::type_info& getTypeInfo() const override {
        return typeid(*this);
    }

    void clear_pins() {
        m_pin_in.clear_pins();
        m_pin_out.clear_pins();
    }

    void addPinInput(NodePinGui* p) {
        m_pin_in.insert(p);
    }

    void addPinOut(NodePinGui*p) {
        m_pin_out.insert(p);
    }

    bool empty() const {
        return m_pin_in.empty() && m_pin_out.empty();
    }

    const char * getName() override {
        return "Group Pin";
    }

private:
    GroupPinIn m_pin_in;
    GroupPinOut m_pin_out;

    //use draw with name
    float draw(NodeView * ,unsigned ) override { return 0.0; }

};


}

