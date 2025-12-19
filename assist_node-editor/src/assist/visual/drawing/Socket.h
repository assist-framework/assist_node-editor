#pragma once

#include "assist/core/model/Base.h"
#include "assist/core/model/BaseLinks.h"
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <assist/visual/Utils.h>

#define PIN_RIGHT_SHIFT 32
#define PIN_ICON_SIZE 24

namespace assist::visual {

class NodeView;
class LinkGui;

enum SocketType {
    INPUT = 0,
    OUTPUT = 1
};

inline ImColor type_to_color(const std::type_info & type_info,int alpha) {
    int type = type_info.hash_code();
    unsigned char R = (type & 0xff);
    unsigned char G = (type & 0xff00) >> 8;
    unsigned char B = (type & 0xff0000) >> 16;

    return ImColor(R*(alpha/255.0), G*(alpha/255.0), B*(alpha/255.0),alpha);
}


inline void fill_signal_message(std::stringstream & msg, core::SignalContainer * sig_container) {
    msg << "**********SIGNALS******************" << std::endl;
    for (auto it = sig_container->getSignals().cbegin();it!=sig_container->getSignals().cend();it++) {
        auto sig = *it;
        msg << core::helper::NameDecoder::decodeClassName(sig->getTypeInfo()) << std::endl;

        const auto & requirements = sig->getInstalledRequirements();
        if (requirements.size()) {
    //        msg << "\t-Test Requirement on :" << std::endl;
            for (auto req: requirements) {
                if (req)
                    msg << " - [R] " << req->getTask()->getName() << ":" << core::helper::NameDecoder::decodeFullName(req->typeInfo()) << std::endl;
                else
                    msg << " - [R] ??? "<< std::endl;
            }
        }

        const auto & tasks = sig->getInstalledInputs();
        if (tasks.size()) {
    //        msg << "\t-Exec :" << std::endl;
            for (auto & in: tasks) {
                msg << " - [I] " << in->getTask()->getName() << ":" << core::helper::NameDecoder::decodeFullName(in->typeInfo()) << std::endl;
            }
        }
        msg << std::endl;
    }
}

inline void fill_allocator_message(std::stringstream & msg,const core::Allocator * allocator) {
    msg << "**********ALLOCATOR******************" << std::endl;
    for (auto it = allocator->getAllocatorMap().cbegin();it!=allocator->getAllocatorMap().cend();it++) {
        msg << " - " << it->first << std::endl;
    }
}

class BaseSocket {
public:

    BaseSocket(NodePinGui * pin)
    : m_ID(this)
    , m_pin(pin)
    {}

    virtual ~BaseSocket() { m_ID = ed::PinId::Invalid; }

    inline ed::PinId getId() const { return m_ID; }

    virtual void draw(NodeView * /*fw*/) const = 0;

    virtual const char * getName() = 0;

    virtual const std::type_info& getTypeInfo() const = 0;

    virtual bool canConnect(BaseSocket * p) = 0;

    virtual void connect(BaseSocket * p)  = 0;

    virtual void disconnect(BaseSocket * p) = 0;

    virtual SocketType type() = 0; // true input / false output

    inline void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) {
        BaseSocket * pin = this;

        if(pin != hoover) {
            beginHooverTime = std::chrono::system_clock::now();
            hoover = pin;
            return;
        }

        if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - beginHooverTime).count() > HOVER_TIME)
        {
            // ConnectablePin * c = getOwner();
            std::stringstream msg;

            msg << core::helper::NameDecoder::decodeFullClassName(getTypeInfo());
            print_insight(msg);


            ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
            float padding = ImGui::GetTextLineHeight() ;

            ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetMousePos() + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding),
                                                      ImGui::GetMousePos() + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                                      ImColor(80, 106, 133), padding*0.2);
            ImGui::GetWindowDrawList()->AddText(ImGui::GetMousePos()+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );
        }
    }

    virtual void menuAction(NodeView * ) {}

    virtual void doubleClickAction(NodeView * ) {}

    virtual unsigned getNbEvent() = 0;

    virtual void update_links() = 0;

    inline void get_links(std::vector<LinkGui*> & links) {
        update_links();
        for (unsigned i=0;i<m_links.size();i++) {
            links.push_back(m_links[i].get());
        }
    }

    inline std::vector<std::shared_ptr<LinkGui>>& get_raw_links() {
        return m_links;
    }

    virtual void print_insight(std::stringstream & msg) = 0;

    inline NodePinGui* get_pin() { return m_pin; }

protected:
    ed::PinId m_ID;
    std::vector<std::shared_ptr<LinkGui> > m_links;
    NodePinGui * m_pin;
};

class SocketData_In : public BaseSocket {
public:

    SocketData_In(core::BaseDataSignal * p, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(p) {}

    const char * getName() override { return getOwner()->getName(); }

    const std::type_info& getTypeInfo() const override { return getOwner()->getTypeInfo(); }

    void draw(NodeView * /*fw*/) const override {
        ed::BeginPin(m_ID, ed::PinKind::Input);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

        int alpha = INVALID_ALPHA;
        if (! getOwner()->isLocalValid()) alpha = VALID_ALPHA;

        bool fill = getOwner()->getLinked() != NULL;

        ImColor color = type_to_color(getOwner()->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE), iconType, fill, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    // void update_links() override;

    SocketType type() override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << getOwner() << ") : v=" << getOwner()->isValid() << std::endl;

        if (! std::string(getOwner()->getHelp()).empty()) {
            msg << getOwner()->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }

        fill_signal_message(msg,getOwner());
        fill_allocator_message(msg,getOwner()->allocator());
    }

    core::BaseDataSignal * getOwner() const { return m_owner; }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

private:
    core::BaseDataSignal * m_owner;
};


class SocketData_Out : public BaseSocket {
public:
    SocketData_Out(core::BaseDataSignal * owner, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) const override {
        ed::BeginPin(m_ID, ed::PinKind::Output);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Diamond;

        int alpha = INVALID_ALPHA;
        if (m_owner->isLocalValid()) alpha = VALID_ALPHA;

        bool fill = m_owner->isValid();

        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE), iconType, fill, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    virtual void doubleClickAction(NodeView * ) override {
        visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
        if (mw) {
            mw->addPopupWidget([this]() {
                auto widget = visual::get_widget(m_owner);
                if (widget) widget->draw();
                return true;
            },m_owner->getName());
        }
    }

    virtual void menuAction(NodeView * ) override {
        if (ImGui::BeginPopup("Pin Menu")) {
            ImGui::Text("%s",m_owner->getName());
            ImGui::Separator();

            auto widget = get_widget(m_owner);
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

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() override { return OUTPUT; }

    unsigned getNbEvent() override { return m_owner->getNbModification(); }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner << ") v=" << m_owner->isValid() << " m=" << m_owner->getNbModification() << std::endl;

         if (! std::string(m_owner->getHelp()).empty()) {
             msg << m_owner->getHelp() << std::endl;
             msg << "****************************" << std::endl;
         }

         fill_signal_message(msg,m_owner);
         fill_allocator_message(msg,m_owner->allocator());
    }

    core::BaseDataSignal * getOwner() { return m_owner; }

private:
    core::BaseDataSignal * m_owner;
};

class SocketLink_In : public BaseSocket {
public:
    SocketLink_In(core::BaseDataLinkIn * owner, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) const override {
        ed::BeginPin(m_ID, ed::PinKind::Input);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

        bool connected = m_owner->isConnected();
        int alpha = INVALID_ALPHA;

        if(auto obj = dynamic_cast<core::BaseDataLinkIn*>(m_owner)) {
            if (connected && obj->getLinked()->isValid()) alpha = VALID_ALPHA;
        } else if(auto obj = dynamic_cast<core::BaseDataLinkInOut*>(m_owner))
            if (connected && obj->getLinked()->isValid()) alpha = VALID_ALPHA;

        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE), iconType, connected, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner << ") " << std::endl;
        msg << "****************************" << std::endl;
        
        if (! std::string(m_owner->getHelp()).empty()) {
            msg << m_owner->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }

        fill_signal_message(msg,m_owner);
        fill_allocator_message(msg,m_owner->allocator());
    }

    core::BaseDataLinkIn * getOwner() { return m_owner; }

private:
    core::BaseDataLinkIn * m_owner;
};

class SocketLink_Out : public BaseSocket {
public:
    SocketLink_Out(core::BaseDataLinkOut * owner, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) const override {
        ed::BeginPin(m_ID, ed::PinKind::Output);

        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

        bool connected = m_owner->isConnected();
        int alpha = INVALID_ALPHA;
        
        if (connected && m_owner->getLinked()->isValid()) alpha = VALID_ALPHA;

        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE), iconType, connected, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() override { return OUTPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner<< ") " << std::endl;
        msg << "****************************" << std::endl;
        
        if (! std::string(m_owner->getHelp()).empty()) {
            msg << m_owner->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }

        fill_signal_message(msg,m_owner);
        fill_allocator_message(msg,m_owner->allocator());
    }

    core::BaseDataLinkOut * getOwner() { return m_owner; }

private:
    core::BaseDataLinkOut * m_owner;
};

class SocketSignal_In : public BaseSocket {
public:
    SocketSignal_In(core::TaskInput_OnBaseSignal * owner, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(owner)
    {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->typeInfo(); }

    void draw(NodeView * ) const override {
        ed::BeginPin(m_ID, ed::PinKind::Input);

        ax::Widgets::IconType iconType = ax::Widgets::IconType::Flow;

        int alpha = VALID_ALPHA;
        // if (!m_owner->isValid()) alpha = INVALID_ALPHA;

        ImColor color = type_to_color(m_owner->typeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE), iconType, true, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    SocketType type() override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner << ")" << std::endl;
//        msg << "****************************" << std::endl;

//        msg << m_owner->getName() << std::endl;
//        msg << "Nb exec : " << m_owner->getNumberOfExecution() << std::endl;
//        msg << "****************************" << std::endl;


        // for (auto it = task->getOutputSignals().cbegin();it!=task->getOutputSignals().cend();it++) {
        //     fill_signal_message(msg,&task->signal_task_validation);
        //     fill_signal_message(msg,&task->signal_task_invalidation);
        // }

        msg << "****************************" << std::endl;
        msg << m_owner->toString() << std::endl;
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;
    
    core::TaskInput_OnBaseSignal * getOwner() const { return m_owner; }

protected:
    core::TaskInput_OnBaseSignal * m_owner;
};

class SocketSignal_Out : public BaseSocket {
public:
    SocketSignal_Out(core::BaseSignalOut * owner, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) const override {
        ed::BeginPin(m_ID, ed::PinKind::Output);

        ax::Widgets::IconType iconType = ax::Widgets::IconType::Flow;

        int alpha = 255;
        bool fill = true;

        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE), iconType, fill, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() override { return OUTPUT; }

    unsigned getNbEvent() override { return m_owner->getNbEvent(); }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner->getNbEvent() << ")" << std::endl;
        msg << "****************************" << std::endl;

        // if (! std::string(m_owner->getHelp()).empty()) {
        //     msg << m_owner->getHelp() << std::endl;
        //     msg << "****************************" << std::endl;
        // }

        // TODO fill_signal_message(msg,m_owner->getSignal());

        fill_signal_message(msg,m_owner);
        fill_allocator_message(msg,m_owner->allocator());
    }

    core::BaseSignalOut * getOwner() { return m_owner; }

private:
    core::BaseSignalOut * m_owner;
};

class SocketList : public BaseSocket {
public:
    SocketList(core::BaseDataListInput * owner, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) const override {
        ed::BeginPin(m_ID, ed::PinKind::Input);

        ax::Widgets::IconType iconType = ax::Widgets::IconType::Grid;

        const double alpha = 255;
        
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);

        ax::Widgets::Icon(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE), iconType, true, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner << ")" << std::endl;
        msg << "****************************" << std::endl;
        
        if (! std::string(m_owner->getHelp()).empty()) {
            msg << m_owner->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }
    }

    core::BaseDataListInput * getOwner() { return m_owner; }

private:
    core::BaseDataListInput * m_owner;
};


class GroupSocketIn : public BaseSocket {
public:
    GroupSocketIn(BaseSocket * owner, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) const override {
        ed::BeginPin(m_ID, ed::PinKind::Input);

        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

        const double alpha = 255;

        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);

        ax::Widgets::Icon(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE), iconType, true, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(BaseSocket * p) override { return false; }

    void connect(BaseSocket * p) override {}

    void disconnect(BaseSocket * p) override {}

    void update_links() override {}

    SocketType type() override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight(std::stringstream &msg) override {
        m_owner->print_insight(msg);
    }

private:
    BaseSocket * m_owner;
};

class GroupSocketOut : public BaseSocket {
public:
    GroupSocketOut(BaseSocket * owner, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) const override {
        ed::BeginPin(m_ID, ed::PinKind::Output);

        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

        const double alpha = 255;

        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);

        ax::Widgets::Icon(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE), iconType, true, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(BaseSocket * p) override { return false; }

    void connect(BaseSocket * p) override {}

    void disconnect(BaseSocket * p) override {}

    void update_links() override {}

    SocketType type() override { return OUTPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight(std::stringstream &msg) override {
        m_owner->print_insight(msg);
    }

private:
    BaseSocket * m_owner;
};


}

