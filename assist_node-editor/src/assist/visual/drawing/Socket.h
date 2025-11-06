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


inline void fill_signal_message(std::stringstream & msg, core::BaseSignal * sig) {
    msg << core::helper::NameDecoder::decodeClassName(sig->getTypeInfo()) << std::endl;

    std::vector<core::BaseLocalTask*> requirements;
    sig->getInstalledRequirementsTasks(requirements);
    if (requirements.size()) {
        msg << "\t-Test Requirement on :" << std::endl;
        for (auto req: requirements) {
            msg << "\t  *" << req->getName() << std::endl;
        }
    }

    std::vector<core::BaseLocalTask*> tasks;
    sig->getInstalledInputsTasks(tasks);
    if (tasks.size()) {
        msg << "\t-Exec :" << std::endl;
        for (auto & in: tasks) {
            msg << "\t  #" << in->getName() << std::endl;
        }
    }
    msg << std::endl;
}

class BaseSocket {
public:

    BaseSocket()
    : m_ID(this)
    {}

    virtual ~BaseSocket() { m_ID = ed::PinId::Invalid; }

    inline ed::PinId getId() const { return m_ID; }

    virtual void draw(NodeView * /*fw*/) = 0;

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
    };

    virtual void print_insight(std::stringstream & msg) = 0;

protected:
    ed::PinId m_ID;
    std::vector<std::shared_ptr<LinkGui> > m_links;
};

class SocketDataOut : public BaseSocket {
public:

    SocketDataOut(core::BaseDataOut * owner)
    : m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) override {
        ed::BeginPin(m_ID, ed::PinKind::Output);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Diamond;

        int alpha = INVALID_ALPHA;
        if (m_owner->isValid()) alpha = VALID_ALPHA;

        const int s_PinIconSize = 24;
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, true, color, ImColor(32, 32, 32, alpha));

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

    SocketType type() { return OUTPUT; }

    unsigned getNbEvent() override { return m_owner->getNbModification(); }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner->getNbModification() << ")" << m_owner->isValid() << std::endl;
        msg << "****************************" << std::endl;

        if (! std::string(m_owner->getHelp()).empty()) {
            msg << m_owner->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }

        for (auto it = m_owner->getSignals().cbegin();it!=m_owner->getSignals().cend();it++) {
            fill_signal_message(msg,*it);
        }
    }

    core::BaseDataOut * getOwner() { return m_owner; }

private:
    core::BaseDataOut * m_owner;
};

class SocketSignalOut : public BaseSocket {
public:

    SocketSignalOut(core::BaseSignalOut * owner)
    : m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) override {
        ed::BeginPin(m_ID, ed::PinKind::Output);

        ax::Widgets::IconType iconType = ax::Widgets::IconType::Flow;

        int alpha = 255;
        bool fill = true;

        const int s_PinIconSize = 24;
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, fill, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() { return OUTPUT; }

    unsigned getNbEvent() override { return m_owner->getNbEvent(); }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner->getNbEvent() << ")" << std::endl;
        msg << "****************************" << std::endl;

        if (! std::string(m_owner->getHelp()).empty()) {
            msg << m_owner->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }

        fill_signal_message(msg,m_owner->getSignal());
    }

    core::BaseSignalOut * getOwner() { return m_owner; }

private:
    core::BaseSignalOut * m_owner;
};

class SocketList : public BaseSocket {
public:

    SocketList(core::BaseDataListInput * owner)
    : m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) override {
        ed::BeginPin(m_ID, ed::PinKind::Input);

        ax::Widgets::IconType iconType = ax::Widgets::IconType::Grid;

        const double alpha = 255;
        const int s_PinIconSize = 24;
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);

        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, true, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() { return INPUT; }

    unsigned getNbEvent() override { return m_owner->getNbEvent(); }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner->getNbEvent() << ")" << std::endl;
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

class SocketLinkInOut_In : public BaseSocket {
public:

    SocketLinkInOut_In(core::BaseDataLinkInOut * owner)
    : m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) override {
        ed::BeginPin(m_ID, ed::PinKind::Input);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

        int alpha = INVALID_ALPHA;
        if (m_owner->isValid()) alpha = VALID_ALPHA;

        bool fill = ! m_owner->isLocalValid();

        const int s_PinIconSize = 24;
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, fill, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() { return INPUT; }

    unsigned getNbEvent() override { return m_owner->getNbEvent(); }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner->getNbEvent() << ")" << m_owner->isValid() << std::endl;
        msg << "****************************" << std::endl;

        if (! std::string(m_owner->getHelp()).empty()) {
            msg << m_owner->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }
    }

    core::BaseDataLinkInOut * getOwner() { return m_owner; }

private:
    core::BaseDataLinkInOut * m_owner;
};

class SocketLinkInOut_Out : public BaseSocket {
public:

    SocketLinkInOut_Out(core::BaseDataLinkInOut * owner)
    : m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) override {
        ed::BeginPin(m_ID, ed::PinKind::Output);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Diamond;

        int alpha = INVALID_ALPHA;
        if (m_owner->isValid()) alpha = VALID_ALPHA;

        bool fill = m_owner->isLocalValid();

        const int s_PinIconSize = 24;
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, fill, color, ImColor(32, 32, 32, alpha));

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

    SocketType type() { return OUTPUT; }

    unsigned getNbEvent() override { return m_owner->getNbModification(); }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner->getNbModification() << ")" << m_owner->isValid() << std::endl;
        msg << "****************************" << std::endl;

        if (! std::string(m_owner->getHelp()).empty()) {
            msg << m_owner->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }

        for (auto it = m_owner->getSignals().cbegin();it!=m_owner->getSignals().cend();it++) {
            fill_signal_message(msg,*it);
        }
    }

    core::BaseDataLinkInOut * getOwner() { return m_owner; }

private:
    core::BaseDataLinkInOut * m_owner;
};

class SocketDataNode_In : public BaseSocket {
public:

    SocketDataNode_In(core::BaseDataNode * owner)
    : m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) override {
        ed::BeginPin(m_ID, ed::PinKind::Input);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

        int alpha = INVALID_ALPHA;
        if (m_owner->isValid()) alpha = VALID_ALPHA;

        bool fill = ! m_owner->isLocalValid();

        const int s_PinIconSize = 24;
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, fill, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() { return INPUT; }

    unsigned getNbEvent() override { return m_owner->getNbEvent(); }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner->getNbEvent() << ")" << m_owner->isValid() << std::endl;
        msg << "****************************" << std::endl;

        if (! std::string(m_owner->getHelp()).empty()) {
            msg << m_owner->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }
    }

    core::BaseDataNode * getOwner() { return m_owner; }

private:
    core::BaseDataNode * m_owner;
};

class SocketDataNode_Out : public BaseSocket {
public:

    SocketDataNode_Out(core::BaseDataNode * owner)
    : m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) override {
        ed::BeginPin(m_ID, ed::PinKind::Output);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Diamond;

        int alpha = INVALID_ALPHA;
        if (m_owner->isValid()) alpha = VALID_ALPHA;

        bool fill = m_owner->isLocalValid();

        const int s_PinIconSize = 24;
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, fill, color, ImColor(32, 32, 32, alpha));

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

    SocketType type() { return OUTPUT; }

    unsigned getNbEvent() override { return m_owner->getNbModification(); }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner->getNbModification() << ")" << m_owner->isValid() << std::endl;
        msg << "****************************" << std::endl;

        if (! std::string(m_owner->getHelp()).empty()) {
            msg << m_owner->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }

        for (auto it = m_owner->getSignals().cbegin();it!=m_owner->getSignals().cend();it++) {
            fill_signal_message(msg,*it);
        }
    }

    core::BaseDataNode * getOwner() { return m_owner; }

private:
    core::BaseDataNode * m_owner;
};

class SocketDataLinkIn : public BaseSocket {
public:

    SocketDataLinkIn(core::BaseDataLinkIn * owner)
    : m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) override {
        ed::BeginPin(m_ID, ed::PinKind::Input);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

        bool connected = m_owner->isConnected();
        int alpha = INVALID_ALPHA;
        if (connected && m_owner->getLinked()->isValid()) alpha = VALID_ALPHA;

        const int s_PinIconSize = 24;
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() { return INPUT; }

    unsigned getNbEvent() override { return m_owner->getNbEvent(); }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner->getNbEvent() << ")" << std::endl;
        msg << "****************************" << std::endl;

        if (! std::string(m_owner->getHelp()).empty()) {
            msg << m_owner->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }
    }

    core::BaseDataLinkIn * getOwner() { return m_owner; }

private:
    core::BaseDataLinkIn * m_owner;
};

class SocketDataLinkOut : public BaseSocket {
public:

    SocketDataLinkOut(core::BaseDataLinkOut * owner)
    : m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) override {
        ed::BeginPin(m_ID, ed::PinKind::Output);

        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

        bool connected = m_owner->isConnected();
        int alpha = INVALID_ALPHA;
        if (connected && m_owner->getLinked()->isValid()) alpha = VALID_ALPHA;

        const int s_PinIconSize = 24;
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() { return OUTPUT; }

    unsigned getNbEvent() override { return m_owner->getNbEvent(); }

    void print_insight(std::stringstream &msg) override {
        msg << "(" << m_owner->getNbEvent() << ")" << std::endl;
        msg << "****************************" << std::endl;

        if (! std::string(m_owner->getHelp()).empty()) {
            msg << m_owner->getHelp() << std::endl;
            msg << "****************************" << std::endl;
        }

        for (auto it = m_owner->getSignals().cbegin();it!=m_owner->getSignals().cend();it++) {
            fill_signal_message(msg,*it);
        }
    }

    core::BaseDataLinkOut * getOwner() { return m_owner; }

private:
    core::BaseDataLinkOut * m_owner;
};

class SocketTaskInSig : public BaseSocket {
public:

    SocketTaskInSig(core::BaseLocalTask * owner)
    : m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * ) override {
        ed::BeginPin(m_ID, ed::PinKind::Input);

        ax::Widgets::IconType iconType = ax::Widgets::IconType::Flow;

        int alpha = VALID_ALPHA;
        if (!m_owner->isValid()) alpha = INVALID_ALPHA;

        const int s_PinIconSize = 24;
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, true, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() { return INPUT; }

    unsigned getNbEvent() override { return m_owner->getNbExec(); }

    void print_insight(std::stringstream &msg) override {
        msg << m_owner->getName() << std::endl;
        msg << "Nb exec : " << m_owner->getNumberOfExecution() << std::endl;
        msg << "****************************" << std::endl;


        // for (auto it = task->getOutputSignals().cbegin();it!=task->getOutputSignals().cend();it++) {
        //     fill_signal_message(msg,&task->signal_task_validation);
        //     fill_signal_message(msg,&task->signal_task_invalidation);
        // }

        msg << "****************************" << std::endl;

        msg << "Requirements:" << std::endl;
        auto req = m_owner->asRequirement();
        for (unsigned i=0;i<req->size();i++) {
            msg << " -" << core::helper::NameDecoder::decodeClassName(req->type(i)) <<
                   " {" << req->toString(i) << "}" <<
                   std::endl;
        }

        msg << "Inputs:" << std::endl;
        auto input = m_owner->asInput();
        for (unsigned i=0;i<input->size();i++) {
            msg << " -" << core::helper::NameDecoder::decodeClassName(input->type(i)) <<
                   " {" << input->toString(i) << "}" <<
                   std::endl;
        }
    }

    core::BaseLocalTask * getOwner() { return m_owner; }

private:
    core::BaseLocalTask * m_owner;
};

class SocketGroup_In : public BaseSocket {
public:

    SocketGroup_In()
    : m_hide_all(true) {}

    const char * getName() override { return "in"; }

    const std::type_info& getTypeInfo() const override { return typeid(this); }

    void draw(NodeView * /*fw*/) {
        ed::BeginPin(m_ID, ed::PinKind::Input);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::RoundSquare;

        const int s_PinIconSize = 24;
        ImColor color(255,0,255,255);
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
                ed::BeginPin((*it)->getId(), ed::PinKind::Input);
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
                (*it)->draw(fw);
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

    void insert(BaseSocket* p) {
        m_pins.insert(p);
    }

    bool empty() const {
        return m_pins.empty();
    }

    SocketType type() override { return INPUT; }

    void doubleClickAction(NodeView * ) override {
        m_hide_all = !m_hide_all;
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    unsigned getNbEvent() override {
        unsigned i=0;
        for (auto it=m_pins.cbegin();it!=m_pins.cend();it++) {
            i+=(*it)->getNbEvent();
        }
        return i;
    }

    void print_insight(std::stringstream &msg) override {

    }

private:
    std::set<BaseSocket*> m_pins;
    bool m_hide_all;
};

class SocketGroup_Out : public BaseSocket {
public:

    SocketGroup_Out()
    : m_hide_all(true) {}

    const char * getName() override { return "out"; }

    const std::type_info& getTypeInfo() const override { return typeid(this); }

    void draw(NodeView * /*fw*/) override {
        ed::BeginPin(m_ID, ed::PinKind::Output);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::RoundSquare;

        const int s_PinIconSize = 24;
        ImColor color(255,0,255,VALID_ALPHA);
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
                ed::BeginPin((*it)->getId(), ed::PinKind::Output);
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
                (*it)->draw(fw);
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

    void insert(BaseSocket* p) {
        m_pins.insert(p);
    }

    bool empty() const {
        return m_pins.empty();
    }

    SocketType type() override { return OUTPUT; }

    void doubleClickAction(NodeView * ) override {
        m_hide_all = !m_hide_all;
    }

    bool canConnect(BaseSocket * p) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    unsigned getNbEvent() override {
        unsigned i=0;
        for (auto it=m_pins.cbegin();it!=m_pins.cend();it++) {
            i+=(*it)->getNbEvent();
        }
        return i;
    }

    void print_insight(std::stringstream &msg) override {

    }

private:
    std::set<BaseSocket*> m_pins;
    bool m_hide_all;
};

}

