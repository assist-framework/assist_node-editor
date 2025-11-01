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

inline ImColor type_to_color(const std::type_info & type_info,int alpha) {
    int type = type_info.hash_code();
    unsigned char R = (type & 0xff);
    unsigned char G = (type & 0xff00) >> 8;
    unsigned char B = (type & 0xff0000) >> 16;

    return ImColor(R*(alpha/255.0), G*(alpha/255.0), B*(alpha/255.0),alpha);
}

class GuiPinData {
public:

    GuiPinData()
    : m_ID(this)
    {}

    virtual ~GuiPinData() { m_ID = ed::PinId::Invalid; }

    inline ed::PinId getId() const { return m_ID; }

    virtual void draw(NodeView * /*fw*/) = 0;

    virtual const char * getName() = 0;

    virtual const std::type_info& getTypeInfo() const = 0;

    virtual bool canConnect(GuiPinData * p) = 0;

    virtual void connect(GuiPinData * p)  = 0;

    virtual void disconnect(GuiPinData * p) = 0;

    virtual PinType type() = 0; // true input / false output

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover);

    virtual void menuAction(NodeView * ) {}

    virtual void doubleClickAction(NodeView * ) {}

protected:
    ed::PinId m_ID;
};

class PinDataOut : public GuiPinData {
public:

    PinDataOut(core::BaseDataOut * owner)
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

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    PinType type() { return OUTPUT; }

private:
    core::BaseDataOut * m_owner;
};

class PinSignalOut : public GuiPinData {
public:

    PinSignalOut(core::BaseSignalOut * owner)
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

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    PinType type() { return OUTPUT; }

private:
    core::BaseSignalOut * m_owner;
};

class PinList : public GuiPinData {
public:

    PinList(core::BaseDataListInput * owner)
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

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    PinType type() { return INPUT; }

private:
    core::BaseDataListInput * m_owner;
};

class PinLinkInOut_In : public GuiPinData {
public:

    PinLinkInOut_In(core::BaseDataLinkInOut * owner)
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

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    PinType type() { return INPUT; }

private:
    core::BaseDataLinkInOut * m_owner;
};

class PinLinkInOut_Out : public GuiPinData {
public:

    PinLinkInOut_Out(core::BaseDataLinkInOut * owner)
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

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    PinType type() { return OUTPUT; }

private:
    core::BaseDataLinkInOut * m_owner;
};

class PinDataNode_In : public GuiPinData {
public:

    PinDataNode_In(core::BaseDataNode * owner)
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

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    PinType type() { return INPUT; }

private:
    core::BaseDataNode * m_owner;
};

class PinDataNode_Out : public GuiPinData {
public:

    PinDataNode_Out(core::BaseDataNode * owner)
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

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    PinType type() { return OUTPUT; }

private:
    core::BaseDataNode * m_owner;
};

class PinDataLinkIn : public GuiPinData {
public:

    PinDataLinkIn(core::BaseDataLinkIn * owner)
    : m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) override {
        ed::BeginPin(m_ID, ed::PinKind::Input);
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

        bool connected = m_owner->hasInput();
        int alpha = INVALID_ALPHA;
        if (connected && m_owner->getLinked()->isValid()) alpha = VALID_ALPHA;

        const int s_PinIconSize = 24;
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    PinType type() { return INPUT; }

private:
    core::BaseDataLinkIn * m_owner;
};

class PinDataLinkOut : public GuiPinData {
public:

    PinDataLinkOut(core::BaseDataLinkOut * owner)
    : m_owner(owner) {}

    const char * getName() override { return m_owner->getName(); }

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void draw(NodeView * /*fw*/) override {
        ed::BeginPin(m_ID, ed::PinKind::Output);

        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;

        bool connected = m_owner->hasOutput();
        int alpha = INVALID_ALPHA;
        if (connected && m_owner->getLinked()->isValid()) alpha = VALID_ALPHA;

        const int s_PinIconSize = 24;
        ImColor color = type_to_color(m_owner->getTypeInfo(),alpha);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));

        ed::EndPin();
    }

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    PinType type() { return OUTPUT; }

private:
    core::BaseDataLinkOut * m_owner;
};

class PinTaskInSig : public GuiPinData {
public:

    PinTaskInSig(core::BaseLocalTask * owner)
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

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    PinType type() { return INPUT; }

private:
    core::BaseLocalTask * m_owner;
};

class GroupPinIn : public GuiPinData {
public:

    GroupPinIn()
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

    void insert(GuiPinData* p) {
        m_pins.insert(p);
    }

    bool empty() const {
        return m_pins.empty();
    }

    PinType type() override { return INPUT; }

    void doubleClickAction(NodeView * ) override {
        m_hide_all = !m_hide_all;
    }

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

private:
    std::set<GuiPinData*> m_pins;
    bool m_hide_all;
};

class GroupPinOut : public GuiPinData {
public:

    GroupPinOut()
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

    void insert(GuiPinData* p) {
        m_pins.insert(p);
    }

    bool empty() const {
        return m_pins.empty();
    }

    PinType type() override { return OUTPUT; }

    void doubleClickAction(NodeView * ) override {
        m_hide_all = !m_hide_all;
    }

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

private:
    std::set<GuiPinData*> m_pins;
    bool m_hide_all;
};

}

