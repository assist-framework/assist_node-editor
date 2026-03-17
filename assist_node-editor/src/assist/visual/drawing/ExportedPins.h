#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/ResizeAreaGui.h>
#include <assist/visual/drawing/NodePinGui.h>

#include <assist/visual/imgui.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/NodeView.h>
#include <assist/visual/drawing/BaseNodeGui.h>

#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/BlockNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/GeneralNodeGui.h>

namespace assist::visual {

class ProxyInputPin : public BaseExternalNodePin {
public:

    ProxyInputPin(core::InputProxy * s)
    : m_owner(s)
    {
        m_internal_link = std::shared_ptr<LinkGui>(new LinkGui(real_socket(),&m_socket_internal));
        m_internal_link->setWidth(1);
        m_internal_link->setColor(ImVec4(0.1,0.1,0.1,0.6));
    }


    const std::type_info& getTypeInfo() const override { return m_owner->getConnectable()->getTypeInfo(); }
    core::BaseConnectable * getConnectable() override { return m_owner->getConnectable(); }

    ed::PinKind external_PinSide() override { return ed::PinKind::Input; }
    ed::PinKind internal_PinSide() override { return ed::PinKind::Output; }

    SocketType external_type() override { return INPUT; }
    SocketType internal_type() override { return OUTPUT; }

    bool extenral_canConnect(BaseSocket * p) override {
        auto s = real_socket();
        if (s == NULL) return false;

        if (auto e = dynamic_cast<ExternalSocket*>(p)) return s->canConnect(e->real_socket());
        else return s->canConnect(p);
    }

    void extenral_connect(BaseSocket * p) override {
        auto s = real_socket();
        if (s == NULL) return;

        if (auto e = dynamic_cast<ExternalSocket*>(p)) return s->connect(e->real_socket());
        else return s->connect(p);
    }

    void extenral_disconnect(BaseSocket * p) override {
        auto s = real_socket();
        if (s == NULL) return;

        if (auto e = dynamic_cast<ExternalSocket*>(p)) return s->disconnect(e->real_socket());
        else return s->connect(p);
    }

    bool internal_canConnect(BaseSocket * ) override { return false; }
    void internal_connect(BaseSocket * ) override {}
    void internal_disconnect(BaseSocket * ) override { m_owner->unExport(); }

    core::ContainerContext * internal_ContainerContext() override { return m_owner->getNodeContext(); }
    core::ContainerContext * external_ContainerContext() override { return m_owner->getConnectable()->getConnectableOwner()->getContainerContext(); }

    Iterable<BaseSocket> input_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_external); }

    Iterable<BaseSocket> output_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_internal); }

    void get_links(std::vector<LinkGui*> & links) override { links.push_back(m_internal_link.get());}

    const char * getName() const override { return m_owner->getName(); }

    void draw_hoover(NodeView * fw) {
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
            fw->draw_tool_tip(m_owner->getConnectable(),[this](){ print_insight(); });
        }
    }

    void print_insight() {
        ImGui::Text("%s : %s",getName(),core::helper::NameDecoder::decodeFullName(getTypeInfo()).c_str());
        ImGui::Text(" - %s:%s",m_owner->getConnectable()->getConnectableOwner()->getContainerContext()->getName(), m_owner->getConnectable()->getName());
    }

    void menuAction(NodeView * ) {
        // if (!ImGui::BeginPopup("Node Menu"))
        //     return;

        if (ImGui::BeginPopup("Pin Menu")) {
            //            std::string user_input = m_pin->getName();
            // if (ImGui::InputText("##name", &user_input, ImGuiInputTextFlags_EnterReturnsTrue)) {
            //     m_pin->setName(user_input);
            // }
            ImGui::TextDisabled("(name= %s)", getName());
            ImGui::TextDisabled("(origin= %s)", getName());

            ImGui::EndPopup();
        }
    }

    BaseSocket * real_socket() override {
        auto pin = NodeEditor::toPinGui(m_owner->getConnectable());
        if (pin) {
            for (auto s : pin->input_sockets()) {
                if (s->type() == INPUT) return s;
            }
        }
        return NULL;
    }

    void drawIcon() {
        auto s = real_socket();
        if(s) s->drawIcon();
    }

protected:
    core::InputProxy * m_owner;
    std::shared_ptr<LinkGui> m_internal_link;

    float do_draw(NodeView * fw,unsigned ) {
        auto p = ImGui::GetCursorPos();

        ImGui::SetCursorPos(p);
        drawIcon();

        ImGui::SetCursorPos(p);
        m_socket_external.drawExported();
        draw_hoover(fw);

        ImGui::SetCursorPos(ImVec2(p.x+PIN_ICON_SIZE*0.5,p.y));
        m_socket_internal.drawExported();
        draw_hoover(fw);

        return 40.0;
    }

    void deletePin() override { m_owner->unExport(); }
};

class ProxyOutputPin : public BaseExternalNodePin {
public:

    ProxyOutputPin(core::OutputProxy * s)
    : m_owner(s)
    {
        m_internal_link = std::shared_ptr<LinkGui>(new LinkGui(&m_socket_internal,real_socket()));
        m_internal_link->setWidth(1);
        m_internal_link->setColor(ImVec4(0.1,0.1,0.1,0.6));
    }

    const std::type_info& getTypeInfo() const override { return m_owner->getConnectable()->getTypeInfo(); }
    core::BaseConnectable * getConnectable() override { return m_owner->getConnectable(); }

    ed::PinKind external_PinSide() override { return ed::PinKind::Output; }
    ed::PinKind internal_PinSide() override { return ed::PinKind::Input; }

    SocketType external_type() override { return OUTPUT; }
    SocketType internal_type() override { return INPUT; }

    bool extenral_canConnect(BaseSocket * p) override {
        auto s = real_socket();
        if (s == NULL) return false;

        if (auto e = dynamic_cast<ExternalSocket*>(p)) return s->canConnect(e->real_socket());
        else return s->canConnect(p);
    }

    void extenral_connect(BaseSocket * p) override {
        auto s = real_socket();
        if (s == NULL) return;

        if (auto e = dynamic_cast<ExternalSocket*>(p)) return s->connect(e->real_socket());
        else return s->connect(p);
    }

    void extenral_disconnect(BaseSocket * p) override {
        auto s = real_socket();
        if (s == NULL) return;

        if (auto e = dynamic_cast<ExternalSocket*>(p)) return s->disconnect(e->real_socket());
        else return s->connect(p);
    }

    bool internal_canConnect(BaseSocket * ) override { return false; }
    void internal_connect(BaseSocket * ) override {}
    void internal_disconnect(BaseSocket * ) override { m_owner->unExport(); }

    core::ContainerContext * internal_ContainerContext() override { return m_owner->getNodeContext(); }
    core::ContainerContext * external_ContainerContext() override { return m_owner->getConnectable()->getConnectableOwner()->getContainerContext(); }

    Iterable<BaseSocket> input_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_internal); }

    Iterable<BaseSocket> output_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_external); }

    void get_links(std::vector<LinkGui*> & links) override { links.push_back(m_internal_link.get()); }

    const char * getName() const override { return m_owner->getName(); }

    void draw_hoover(NodeView * fw) {
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
            fw->draw_tool_tip(m_owner->getConnectable(),[this](){ print_insight(); });
        }
    }

    void print_insight() {
        ImGui::Text("%s : %s",getName(),core::helper::NameDecoder::decodeFullName(getTypeInfo()).c_str());
        ImGui::Text(" - %s:%s",m_owner->getConnectable()->getConnectableOwner()->getContainerContext()->getName(), m_owner->getConnectable()->getName());
    }

    void menuAction(NodeView * ) {}

    BaseSocket * real_socket() override {
        auto pin = NodeEditor::toPinGui(m_owner->getConnectable());
        if (pin) {
            for (auto s : pin->output_sockets()) {
                if (s->type() == OUTPUT) return s;
            }
        }
        return NULL;
    }

    void drawIcon() {
        auto s = real_socket();
        if(s) s->drawIcon();
    }

protected:
    core::OutputProxy * m_owner;
    std::shared_ptr<LinkGui> m_internal_link;

    float do_draw(NodeView * fw,unsigned x) {
        auto p = ImGui::GetCursorPos() + ImVec2(x,0);

        ImGui::SetCursorPos(p);
        drawIcon();

        ImGui::SetCursorPos(p);
        m_socket_internal.drawExported();
        draw_hoover(fw);
        ImGui::SetCursorPos(ImVec2(p.x+PIN_ICON_SIZE*0.5,p.y));
        m_socket_external.drawExported();
        draw_hoover(fw);

        return 40.0;
    }


    void deletePin() override { m_owner->unExport(); }

};

class MultiplexLinkPinInput : public BaseExternalNodePin {
public:

    MultiplexLinkPinInput(core::BaseMultiplexorLinkInputAccessor * s)
    : m_owner(s)
    {}

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }
    core::BaseConnectable * getConnectable() override { return m_owner; }

    ed::PinKind external_PinSide() override { return ed::PinKind::Input; }
    ed::PinKind internal_PinSide() override { return ed::PinKind::Output; }

    SocketType external_type() override { return INPUT; }
    SocketType internal_type() override { return OUTPUT; }

    bool extenral_canConnect(BaseSocket * p) override { return false; }
    void extenral_connect(BaseSocket * p) override {}
    void extenral_disconnect(BaseSocket * p) override {}

    bool internal_canConnect(BaseSocket * ) override { return false; }
    void internal_connect(BaseSocket * ) override {}
    void internal_disconnect(BaseSocket * ) override {}

    core::ContainerContext * internal_ContainerContext() override { return m_owner->getNodeContext(); }
    core::ContainerContext * external_ContainerContext() override { return m_owner->getConnectableOwner()->getContainerContext(); }

    core::BaseMultiplexAccessorInput * getMultiplex() const { return m_owner; }

    Iterable<BaseSocket> input_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_external); }

    Iterable<BaseSocket> output_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_internal); }

    void get_links(std::vector<LinkGui*> & links) override {
        // m_socket_exported.update_links();
        // m_socket_exported.get_links(links);

        // m_socket_internal.update_links();
        // m_socket_internal.get_links(links);
    }

    void draw_hoover(NodeView * fw) {
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
            fw->draw_tool_tip(m_owner,[this](){ print_insight(); });
        }
    }

    void print_insight() {
        ImGui::Text("%s : %s",getName(),core::helper::NameDecoder::decodeFullName(getTypeInfo()).c_str());
        ImGui::Text(" - %s:%s",m_owner->getConnectableOwner()->getContainerContext()->getName(), m_owner->getName());
    }

    void menuAction(NodeView * ) {
        // if (!ImGui::BeginPopup("Node Menu"))
        //     return;

        if (ImGui::BeginPopup("Pin Menu")) {
            //            std::string user_input = m_pin->getName();
            // if (ImGui::InputText("##name", &user_input, ImGuiInputTextFlags_EnterReturnsTrue)) {
            //     m_pin->setName(user_input);
            // }
            ImGui::TextDisabled("(name= %s)", getName());
            ImGui::TextDisabled("(origin= %s)", getName());

            ImGui::EndPopup();
        }
    }

    const char * getName() const override { return getMultiplex()->getName(); }

    void drawIcon();

    BaseSocket * real_socket() override { return &m_socket_external; }

protected:
    core::BaseMultiplexorLinkInputAccessor * m_owner;

    float do_draw(NodeView * fw,unsigned ) {
        auto p = ImGui::GetCursorPos();

        ImGui::SetCursorPos(p);
        drawIcon();

        ImGui::SetCursorPos(p);
        m_socket_external.drawExported();
        draw_hoover(fw);

        ImGui::SetCursorPos(ImVec2(p.x+PIN_ICON_SIZE*0.5,p.y));
        m_socket_internal.drawExported();
        draw_hoover(fw);

        return 40.0;
    }

    void deletePin() override { }
};

class MultiplexLinkPinOutput : public BaseExternalNodePin {
public:

    MultiplexLinkPinOutput(core::BaseMultiplexorLinkOutputAccessor * s)
    : m_owner(s)
    {}

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }
    core::BaseConnectable * getConnectable() override { return m_owner; }

    ed::PinKind external_PinSide() override { return ed::PinKind::Output; }
    ed::PinKind internal_PinSide() override { return ed::PinKind::Input; }

    SocketType external_type() override { return OUTPUT; }
    SocketType internal_type() override { return INPUT; }

    bool extenral_canConnect(BaseSocket * p) override { return false; }
    void extenral_connect(BaseSocket * p) override {}
    void extenral_disconnect(BaseSocket * p) override {}

    bool internal_canConnect(BaseSocket * ) override { return false; }
    void internal_connect(BaseSocket * ) override {}
    void internal_disconnect(BaseSocket * ) override {}

    core::ContainerContext * internal_ContainerContext() override { return m_owner->getNodeContext(); }
    core::ContainerContext * external_ContainerContext() override { return m_owner->getConnectableOwner()->getContainerContext(); }

    core::BaseMultiplexAccessorOutput * getMultiplex() const { return m_owner; }

    Iterable<BaseSocket> input_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_internal); }

    Iterable<BaseSocket> output_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_external); }

    void get_links(std::vector<LinkGui*> & links) override {
        // m_socket_exported.update_links();
        // m_socket_exported.get_links(links);

        // m_socket_internal.update_links();
        // m_socket_internal.get_links(links);
    }

    const char * getName() const override { return getMultiplex()->getName(); }

    void draw_hoover(NodeView * fw) {
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
            fw->draw_tool_tip(m_owner,[this](){ print_insight(); });
        }
    }

    void print_insight() {
        ImGui::Text("%s : %s",getName(),core::helper::NameDecoder::decodeFullName(getTypeInfo()).c_str());
        ImGui::Text(" - %s:%s",m_owner->getConnectableOwner()->getContainerContext()->getName(), m_owner->getName());
    }

    void menuAction(NodeView * ) {}

    void drawIcon();

    BaseSocket * real_socket() override { return &m_socket_external; }

protected:
    core::BaseMultiplexorLinkOutputAccessor * m_owner;

    float do_draw(NodeView * fw,unsigned x) {
        auto p = ImGui::GetCursorPos() + ImVec2(x,0);

        ImGui::SetCursorPos(p);
        drawIcon();

        ImGui::SetCursorPos(p);
        m_socket_internal.drawExported();
        draw_hoover(fw);
        ImGui::SetCursorPos(ImVec2(p.x+PIN_ICON_SIZE*0.5,p.y));
        m_socket_external.drawExported();
        draw_hoover(fw);

        return 40.0;
    }

    void deletePin() override { }
};

class MultiplexSignalPinInput : public BaseExternalNodePin {
public:

    MultiplexSignalPinInput(core::BaseMultiplexorSignalInputAccessor * s)
    : m_owner(s)
    {}

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }
    core::BaseConnectable * getConnectable() override { return m_owner; }

    ed::PinKind external_PinSide() override { return ed::PinKind::Input; }
    ed::PinKind internal_PinSide() override { return ed::PinKind::Output; }

    SocketType external_type() override { return INPUT; }
    SocketType internal_type() override { return OUTPUT; }

    bool extenral_canConnect(BaseSocket * p) override { return false; }
    void extenral_connect(BaseSocket * p) override {}
    void extenral_disconnect(BaseSocket * p) override {}

    bool internal_canConnect(BaseSocket * ) override { return false; }
    void internal_connect(BaseSocket * ) override {}
    void internal_disconnect(BaseSocket * ) override {}

    core::ContainerContext * internal_ContainerContext() override { return m_owner->getNodeContext(); }
    core::ContainerContext * external_ContainerContext() override { return m_owner->getConnectableOwner()->getContainerContext(); }

    core::BaseMultiplexAccessorInput * getMultiplex() const { return m_owner; }

    Iterable<BaseSocket> input_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_external); }

    Iterable<BaseSocket> output_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_internal); }

    void get_links(std::vector<LinkGui*> & links) override {
        // m_socket_exported.update_links();
        // m_socket_exported.get_links(links);

        // m_socket_internal.update_links();
        // m_socket_internal.get_links(links);
    }

    void draw_hoover(NodeView * fw) {
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
            fw->draw_tool_tip(m_owner,[this](){ print_insight(); });
        }
    }

    void print_insight() {
        ImGui::Text("%s : %s",getName(),core::helper::NameDecoder::decodeFullName(getTypeInfo()).c_str());
        ImGui::Text(" - %s:%s",m_owner->getConnectableOwner()->getContainerContext()->getName(), m_owner->getName());
    }

    void menuAction(NodeView * ) {
        // if (!ImGui::BeginPopup("Node Menu"))
        //     return;

        if (ImGui::BeginPopup("Pin Menu")) {
            //            std::string user_input = m_pin->getName();
            // if (ImGui::InputText("##name", &user_input, ImGuiInputTextFlags_EnterReturnsTrue)) {
            //     m_pin->setName(user_input);
            // }
            ImGui::TextDisabled("(name= %s)", getName());
            ImGui::TextDisabled("(origin= %s)", getName());

            ImGui::EndPopup();
        }
    }

    const char * getName() const override { return getMultiplex()->getName(); }

    void drawIcon();

    BaseSocket * real_socket() override { return &m_socket_external; }

protected:
    core::BaseMultiplexorSignalInputAccessor * m_owner;

    float do_draw(NodeView * fw,unsigned ) {
        auto p = ImGui::GetCursorPos();

        ImGui::SetCursorPos(p);
        drawIcon();

        ImGui::SetCursorPos(p);
        m_socket_external.drawExported();
        draw_hoover(fw);

        ImGui::SetCursorPos(ImVec2(p.x+PIN_ICON_SIZE*0.5,p.y));
        m_socket_internal.drawExported();
        draw_hoover(fw);

        return 40.0;
    }

    void deletePin() override { }
};

class MultiplexSignalPinOutput : public BaseExternalNodePin {
public:

    MultiplexSignalPinOutput(core::BaseMultiplexorSignalOutputAccessor * s)
    : m_owner(s)
    {}

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }
    core::BaseConnectable * getConnectable() override { return m_owner; }

    ed::PinKind external_PinSide() override { return ed::PinKind::Output; }
    ed::PinKind internal_PinSide() override { return ed::PinKind::Input; }

    SocketType external_type() override { return OUTPUT; }
    SocketType internal_type() override { return INPUT; }

    bool extenral_canConnect(BaseSocket * p) override { return false; }
    void extenral_connect(BaseSocket * p) override {}
    void extenral_disconnect(BaseSocket * p) override {}

    bool internal_canConnect(BaseSocket * ) override { return false; }
    void internal_connect(BaseSocket * ) override {}
    void internal_disconnect(BaseSocket * ) override {}

    core::ContainerContext * internal_ContainerContext() override { return m_owner->getNodeContext(); }
    core::ContainerContext * external_ContainerContext() override { return m_owner->getConnectableOwner()->getContainerContext(); }

    core::BaseMultiplexAccessorOutput * getMultiplex() const { return m_owner; }

    Iterable<BaseSocket> input_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_internal); }

    Iterable<BaseSocket> output_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_external); }

    void get_links(std::vector<LinkGui*> & links) override {
        // m_socket_exported.update_links();
        // m_socket_exported.get_links(links);

        // m_socket_internal.update_links();
        // m_socket_internal.get_links(links);
    }

    const char * getName() const override { return getMultiplex()->getName(); }

    void draw_hoover(NodeView * fw) {
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
            fw->draw_tool_tip(m_owner,[this](){ print_insight(); });
        }
    }

    void print_insight() {
        ImGui::Text("%s : %s",getName(),core::helper::NameDecoder::decodeFullName(getTypeInfo()).c_str());
        ImGui::Text(" - %s:%s",m_owner->getConnectableOwner()->getContainerContext()->getName(), m_owner->getName());
    }

    void menuAction(NodeView * ) {}

    void drawIcon();

    BaseSocket * real_socket() override { return &m_socket_external; }

protected:
    core::BaseMultiplexorSignalOutputAccessor * m_owner;

    float do_draw(NodeView * fw,unsigned x) {
        auto p = ImGui::GetCursorPos() + ImVec2(x,0);

        ImGui::SetCursorPos(p);
        drawIcon();

        ImGui::SetCursorPos(p);
        m_socket_internal.drawExported();
        draw_hoover(fw);
        ImGui::SetCursorPos(ImVec2(p.x+PIN_ICON_SIZE*0.5,p.y));
        m_socket_external.drawExported();
        draw_hoover(fw);

        return 40.0;
    }

    void deletePin() override { }
};

}

