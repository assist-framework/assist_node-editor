#pragma once

#include <node-editor.h>
#include <assist/core/model/Base.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <assist/visual/Utils.h>
#include <assist/visual/Icons.h>

namespace assist::visual {

class LinkGui;

inline ImColor type_to_color(const std::type_info & type_info,int alpha) {
    int type = type_info.hash_code();
    unsigned char R = (type & 0xff);
    unsigned char G = (type & 0xff00) >> 8;
    unsigned char B = (type & 0xff0000) >> 16;

    return ImColor(R*(alpha/255.0), G*(alpha/255.0), B*(alpha/255.0),alpha);
}


inline void fill_signal_message(core::SignalContainer * sig_container) {
    ImGui::SeparatorText("Signal activity");
    for (auto sig : sig_container->getSignals()) {
        ImGui::Text("%s",core::helper::NameDecoder::decodeFullName(sig->getSignalTypeInfo()).c_str());

        const auto & requirements = sig->getInstalledRequirements();
        if (! requirements.empty()) {
            //        msg << "\t-Test Requirement on :" << std::endl;
            for (auto req: requirements) {
                ImGui::Text(" - [R] %s : %s",req->getTask()->getName(),core::helper::NameDecoder::decodeFullName(typeid(*req)).c_str());
            }
        }

        const auto & tasks = sig->getInstalledInputs();
        if (! tasks.empty()) {
            //        msg << "\t-Exec :" << std::endl;
            for (const auto & in: tasks) {
                ImGui::Text(" - [I] %s : %s",in->getTask()->getName(),core::helper::NameDecoder::decodeFullName(typeid(*in)).c_str());
            }
        }


        const auto & cb = sig->getInstalledCallbacks();
        if (! cb.empty()) {
            //        msg << "\t-Exec :" << std::endl;
            for (const auto & c: cb) {
                ImGui::Text(" - [C] %s",core::helper::NameDecoder::decodeFullName(typeid(*c)).c_str());
            }
        }
    }
}

inline void fill_allocator_message(core::Allocator * allocator) {
    auto & map = assist::core::Context::getRootContext()->getAllocatorMap();
    auto it = map.find(allocator);
    if (it != map.cend()) {
        ImGui::Text("Tracked lifetime dependencies: %lu", it->second.size());
        for (auto a : it->second) {
            std::string str = core::helper::NameDecoder::decodeFullName(typeid(*a.first));
            ImGui::Text(" - %s", str.c_str());
        }
    }
}

class BaseSocket : public core::Allocator {
public:

    BaseSocket(NodePinGui * pin)
        : m_ID(this)
        , m_pin(pin)
    {}

    Sentinelle destroySentinelle() const { return Sentinelle(this); }
    virtual ~BaseSocket() {
        BaseSocket::destroySentinelle();
        m_ID = ed::PinId::Invalid;
    }

    inline ed::PinId getId() const { return m_ID; }

    virtual void draw(BaseNodeViewer * fw) final;

    const char * getName();

    virtual void drawIcon() const = 0;

    virtual const std::type_info& getSocketTypeInfo() const = 0;

    virtual bool canConnect(BaseSocket * p, std::stringstream *err) = 0;

    virtual void connect(BaseSocket * p)  = 0;

    virtual void disconnect(BaseSocket * p) = 0;

    virtual SocketType type() const = 0; // true input / false output

    virtual void menuAction(BaseNodeViewer * ) {}

    virtual void doubleClickAction(BaseNodeViewer * ) {}

    virtual unsigned getNbEvent() = 0;

    virtual void update_links() = 0;

    inline void get_links(std::unordered_set<LinkGui*> & links) {
        update_links();
        for (unsigned i=0;i<m_links.size();i++) {
            links.insert(m_links[i].get());
        }
    }

    inline std::vector<std::shared_ptr<LinkGui>>& get_raw_links() {
        return m_links;
    }

    virtual void print_insight() = 0;

    inline NodePinGui* get_pin() { return m_pin; }

    bool isVisible() const {
        return visibility || is_forced_visible;
    }

    bool isForcedVisible() const {
        return is_forced_visible;
    }


    void setVisibility(bool b) {
        visibility = b;
    }

    virtual void notify_connected(BaseSocket*);

    virtual core::BaseConnectable * getConnectable() = 0;

    virtual core::ContainerContext * getContainerContext() {
        return getConnectable()->getConnectableOwner()->getContainerContext();
    }

    virtual BaseSocket * realSocket() { return this; }

protected:
    ed::PinId m_ID;
    std::vector<std::shared_ptr<LinkGui> > m_links;
    NodePinGui * m_pin;

    bool visibility = false;
    mutable bool is_forced_visible = false;
};

class SocketData_InOut : public BaseSocket {
public:

    SocketData_InOut(core::BaseDataSignal * p, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(p) {}

    void drawIcon() const override {
        if (ImGui::IsRectVisible(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE))) {
            bool fill = getOwner()->getLinked() != NULL;

            ImColor color = type_to_color(getOwner()->getDataTypeInfo(),255);

            auto cursorPos = ImGui::GetCursorScreenPos();
            auto drawList  = ImGui::GetWindowDrawList();

            ImRect rect(cursorPos,cursorPos + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));

            PinIcon::drawCircleDiamand(drawList,rect,fill,color,INPUT,ImColor(32,32,32,255));
        }

        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    }

    const std::type_info& getSocketTypeInfo() const override { return getOwner()->getDataTypeInfo(); }

    SocketType type() const override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight() override {
        ImGui::Text("%s",core::helper::NameDecoder::decodeFullName(getOwner()->getDataTypeInfo()).c_str());
        ImGui::Text("Valid: %s", getOwner()->isValid() ? "yes" : "no");

        ImGui::Separator();
        if (! std::string(getOwner()->getHelp()).empty()) {
            ImGui::Text("%s",getOwner()->getHelp());
        }
        ImGui::Separator();
        fill_signal_message(getOwner());

        ImGui::Separator();
        fill_allocator_message(getOwner());
    }

    core::BaseDataSignal * getOwner() const { return m_owner; }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    core::BaseConnectable * getConnectable() override { return m_owner; }

private:
    core::BaseDataSignal * m_owner;
};

class SocketData_In : public BaseSocket {
public:

    SocketData_In(core::BaseDataSignal * p, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(p) {}

    void drawIcon() const override {
        if (ImGui::IsRectVisible(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE))) {
            bool fill = getOwner()->getLinked() != NULL;

            int alpha = INVALID_ALPHA;
            if (! getOwner()->isLocalValid()) alpha = VALID_ALPHA;
            ImColor color = type_to_color(getOwner()->getDataTypeInfo(),alpha);

            auto cursorPos = ImGui::GetCursorScreenPos();
            auto drawList  = ImGui::GetWindowDrawList();

            ImRect rect(cursorPos,cursorPos + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));

            PinIcon::drawDiamond(drawList,rect,fill,color,INPUT,ImColor(32,32,32,alpha));
        }

        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    }

    const std::type_info& getSocketTypeInfo() const override { return getOwner()->getDataTypeInfo(); }

    SocketType type() const override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight() override {
        ImGui::Text("%s",core::helper::NameDecoder::decodeFullName(getOwner()->getDataTypeInfo()).c_str());
        ImGui::Text("Valid: %s", getOwner()->isValid() ? "yes" : "no");

        ImGui::Separator();
        if (! std::string(getOwner()->getHelp()).empty()) {
            ImGui::Text("%s",getOwner()->getHelp());
        }
        ImGui::Separator();
        fill_signal_message(getOwner());

        ImGui::Separator();
        fill_allocator_message(getOwner());
    }

    core::BaseDataSignal * getOwner() const { return m_owner; }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    core::BaseConnectable * getConnectable() override { return m_owner; }

private:
    core::BaseDataSignal * m_owner;
};


class SocketData_Out : public BaseSocket {
public:
    SocketData_Out(core::BaseDataSignal * owner, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(owner) {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getDataTypeInfo(); }

    void drawIcon() const override {
        if (ImGui::IsRectVisible(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE))) {

            bool fill = m_owner->isValid();

            int alpha = INVALID_ALPHA;
            if (m_owner->isLocalValid()) alpha = VALID_ALPHA;

            ImColor color = type_to_color(m_owner->getDataTypeInfo(),alpha);

            auto cursorPos = ImGui::GetCursorScreenPos();
            auto drawList  = ImGui::GetWindowDrawList();

            ImRect rect(cursorPos,cursorPos + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));

            PinIcon::drawDiamond(drawList,rect,fill,color,OUTPUT,ImColor(32,32,32,alpha));
        }

        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    }

    virtual void doubleClickAction(BaseNodeViewer * ) override {
        visual::MainWindow * mw = visual::MainWindow::getActiveWindow();
        if (mw) {
            mw->addPopupWidget([this]() {
                auto widget = visual::get_widget(m_owner);
                if (widget) widget->draw();
                return true;
            },m_owner->getName());
        }
    }

    virtual void menuAction(BaseNodeViewer * ) override {
        if (ImGui::BeginPopup("Pin Menu")) {
            ImGui::Text("%s",m_owner->getName());
            ImGui::Separator();

            auto widget = get_widget(m_owner);
            if (widget) widget->draw();

            ImGui::EndPopup();
        }
    }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() const override { return OUTPUT; }

    unsigned getNbEvent() override { return m_owner->getNbModification(); }

    void print_insight() override {
        ImGui::Text("%s",core::helper::NameDecoder::decodeFullName(getOwner()->getDataTypeInfo()).c_str());
        ImGui::Text("Valid: %s", getOwner()->isValid() ? "yes" : "no");
        ImGui::Text("Modifications: %ld", m_owner->getNbModification());
        ImGui::Separator();
        if (! std::string(getOwner()->getHelp()).empty()) {
            ImGui::Text("%s",getOwner()->getHelp());
        }
        ImGui::Separator();
        fill_signal_message(getOwner());

        ImGui::Separator();
        fill_allocator_message(getOwner());
    }

    core::BaseDataSignal * getOwner() { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

protected:
    core::BaseDataSignal * m_owner;
};


class SocketInterface : public SocketData_Out {
public:
    SocketInterface(core::BaseDataSignal * owner, NodePinGui * pin)
        : SocketData_Out(owner,pin) {}

    void drawIcon() const override {
        if (ImGui::IsRectVisible(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE))) {

            int alpha = INVALID_ALPHA;
            if (m_owner->isLocalValid()) alpha = VALID_ALPHA;

            ImColor color = type_to_color(m_owner->getDataTypeInfo(),alpha);

            auto cursorPos = ImGui::GetCursorScreenPos();
            auto drawList  = ImGui::GetWindowDrawList();

            ImRect rect(cursorPos,cursorPos + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));

            PinIcon::drawInterface(drawList,rect,color);
        }

        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    }

};

class SocketLink_In : public BaseSocket {
public:
    SocketLink_In(core::BaseDataLinkIn * owner, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(owner) {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getDataTypeInfo(); }

    void drawIcon() const override {

        bool connected = m_owner->isConnected();

        int alpha = INVALID_ALPHA;

        if (auto obj = dynamic_cast<core::BaseDataLinkIn*>(m_owner)) {
            if (connected && obj->getLinked()->isValid())
                alpha = VALID_ALPHA;

        } else if (auto obj = dynamic_cast<core::BaseDataLinkInOut*>(m_owner)) {
            if (connected && obj->getLinked()->isValid())
                alpha = VALID_ALPHA;
        }

        if (ImGui::IsRectVisible(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE))) {
            ImColor color = type_to_color(m_owner->getDataTypeInfo(),alpha);

            auto cursorPos = ImGui::GetCursorScreenPos();
            auto drawList  = ImGui::GetWindowDrawList();

            ImRect rect(cursorPos,cursorPos + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));

            PinIcon::drawCircle(drawList,rect,connected,color,INPUT,ImColor(32,32,32,alpha));
        }

        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() const override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight() override {
        ImGui::Text("%s",core::helper::NameDecoder::decodeFullName(getOwner()->getDataTypeInfo()).c_str());
        ImGui::Text("Valid: %s", getOwner()->isValid() ? "yes" : "no");
        ImGui::Separator();
        if (! std::string(getOwner()->getHelp()).empty()) {
            ImGui::Text("%s",getOwner()->getHelp());
        }
        ImGui::Separator();
        fill_signal_message(getOwner());

        ImGui::Separator();
        fill_allocator_message(getOwner());
    }

    core::BaseDataLinkIn * getOwner() { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

private:
    core::BaseDataLinkIn * m_owner;
};

class SocketLink_Out : public BaseSocket {
public:
    SocketLink_Out(core::BaseDataLinkOut * owner, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(owner) {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getDataTypeInfo(); }

    void drawIcon() const override {
        bool connected = m_owner->isConnected();

        int alpha = INVALID_ALPHA;

        if (connected && m_owner->getLinked()->isValid())
            alpha = VALID_ALPHA;

        if (ImGui::IsRectVisible(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE))) {
            ImColor color = type_to_color(m_owner->getDataTypeInfo(),alpha);

            auto cursorPos = ImGui::GetCursorScreenPos();
            auto drawList  = ImGui::GetWindowDrawList();

            ImRect rect(cursorPos,cursorPos + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));

            PinIcon::drawCircle(drawList,rect,connected,color,OUTPUT,ImColor(32,32,32,alpha));
        }

        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() const override { return OUTPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight() override {
        ImGui::Text("%s",core::helper::NameDecoder::decodeFullName(getOwner()->getDataTypeInfo()).c_str());
        ImGui::Text("Valid: %s", getOwner()->isValid() ? "yes" : "no");
        ImGui::Separator();
        if (! std::string(getOwner()->getHelp()).empty()) {
            ImGui::Text("%s",getOwner()->getHelp());
        }
        ImGui::Separator();
        fill_signal_message(getOwner());

        ImGui::Separator();
        fill_allocator_message(getOwner());
    }

    core::BaseDataLinkOut * getOwner() { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

protected:
    core::BaseDataLinkOut * m_owner;
};

class SocketSignal_In : public BaseSocket {
public:
    SocketSignal_In(core::TaskInput_BaseConnectable * owner, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(owner)
    {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getSignalTypeInfo(); }

    void drawIcon() const override {

        int alpha = VALID_ALPHA;
        // if (!m_owner->isValid()) alpha = INVALID_ALPHA;

        if (ImGui::IsRectVisible(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE))) {
            ImColor color = type_to_color(m_owner->getSignalTypeInfo(),alpha);

            auto cursorPos = ImGui::GetCursorScreenPos();
            auto drawList  = ImGui::GetWindowDrawList();

            ImRect rect(cursorPos,cursorPos + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));

            PinIcon::drawFlow(drawList,rect,true,color,INPUT,ImColor(32,32,32,alpha));
        }

        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    }

    SocketType type() const override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight() override {
        ImGui::Text("%s",core::helper::NameDecoder::decodeFullName(getOwner()->getSignalTypeInfo()).c_str());
        ImGui::Separator();
        if (! std::string(getOwner()->getHelp()).empty()) {
            ImGui::Text("%s",getOwner()->getHelp());
        }
        ImGui::Separator();
        fill_signal_message(getOwner());

        ImGui::Separator();
        fill_allocator_message(getOwner());

        ImGui::Separator();
        ImGui::Text("%s",m_owner->toString().c_str());
    }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;
    
    core::TaskInput_BaseConnectable * getOwner() const { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

protected:
    core::TaskInput_BaseConnectable * m_owner;
};

class SocketSignal_Out : public BaseSocket {
public:
    SocketSignal_Out(core::BaseSignalOut * owner, NodePinGui * pin)
        : BaseSocket(pin)
        , m_owner(owner) {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getSignalTypeInfo(); }

    void drawIcon() const override {
        int alpha = 255;
        bool fill = true;

        if (ImGui::IsRectVisible(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE))) {
            ImColor color = type_to_color(m_owner->getSignalTypeInfo(),alpha);

            auto cursorPos = ImGui::GetCursorScreenPos();
            auto drawList  = ImGui::GetWindowDrawList();

            ImRect rect(cursorPos,cursorPos + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));

            PinIcon::drawFlow(drawList,rect,fill,color,OUTPUT,ImColor(32,32,32,alpha));
        }

        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    }
    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() const override { return OUTPUT; }

    unsigned getNbEvent() override { return m_owner->getNbEvent(); }

    void print_insight() override {
        ImGui::Text("%s",core::helper::NameDecoder::decodeFullName(getOwner()->getSignalTypeInfo()).c_str());
        ImGui::Separator();
        if (! std::string(getOwner()->getHelp()).empty()) {
            ImGui::Text("%s",getOwner()->getHelp());
        }
        ImGui::Separator();
        fill_signal_message(getOwner());

        ImGui::Separator();
        fill_allocator_message(getOwner());
    }

    core::BaseSignalOut * getOwner() { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

private:
    core::BaseSignalOut * m_owner;
};

class SocketListInput : public BaseSocket {
public:
    SocketListInput(core::BaseDataListInput * owner, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(owner) {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getDataTypeInfo(); }

    void drawIcon() const override {
        const double alpha = 255;

        if (ImGui::IsRectVisible(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE))) {
            ImColor color = type_to_color(m_owner->getDataTypeInfo(),alpha);

            auto cursorPos = ImGui::GetCursorScreenPos();
            auto drawList  = ImGui::GetWindowDrawList();

            ImRect rect(cursorPos,cursorPos + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));

            PinIcon::drawGrid(drawList,rect,true,color,INPUT,ImColor(32,32,32,alpha));
        }

        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() const override { return INPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight() override {
        ImGui::Text("%s",core::helper::NameDecoder::decodeFullName(getOwner()->getDataTypeInfo()).c_str());
        ImGui::Separator();
        if (! std::string(getOwner()->getHelp()).empty()) {
            ImGui::Text("%s",getOwner()->getHelp());
        }
        ImGui::Separator();
        fill_signal_message(getOwner());

        ImGui::Separator();
        fill_allocator_message(getOwner());
    }

    core::BaseDataListInput * getOwner() { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

private:
    core::BaseDataListInput * m_owner;
};

class SocketListOutput : public BaseSocket {
public:
    SocketListOutput(core::BaseDataListOutput * owner, NodePinGui * pin)
    : BaseSocket(pin)
    , m_owner(owner) {}

    const std::type_info& getSocketTypeInfo() const override { return m_owner->getDataTypeInfo(); }

    void drawIcon() const override {
        const double alpha = 255;

        if (ImGui::IsRectVisible(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE))) {
            ImColor color = type_to_color(m_owner->getDataTypeInfo(),alpha);

            auto cursorPos = ImGui::GetCursorScreenPos();
            auto drawList  = ImGui::GetWindowDrawList();

            ImRect rect(cursorPos,cursorPos + ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));

            PinIcon::drawGrid(drawList,rect,true,color,OUTPUT,ImColor(32,32,32,alpha));
        }

        ImGui::Dummy(ImVec2(PIN_ICON_SIZE, PIN_ICON_SIZE));
    }

    bool canConnect(BaseSocket * p, std::stringstream *err) override;

    void connect(BaseSocket * p) override;

    void disconnect(BaseSocket * p) override;

    void update_links() override;

    SocketType type() const override { return OUTPUT; }

    unsigned getNbEvent() override { return 0; }

    void print_insight() override {
        ImGui::Text("%s",core::helper::NameDecoder::decodeFullName(getOwner()->getDataTypeInfo()).c_str());
        ImGui::Separator();
        if (! std::string(getOwner()->getHelp()).empty()) {
            ImGui::Text("%s",getOwner()->getHelp());
        }
        ImGui::Separator();
        fill_signal_message(getOwner());

        ImGui::Separator();
        fill_allocator_message(getOwner());
    }

    core::BaseDataListOutput * getOwner() { return m_owner; }

    core::BaseConnectable * getConnectable() override { return m_owner; }

private:
    core::BaseDataListOutput * m_owner;
};

}
