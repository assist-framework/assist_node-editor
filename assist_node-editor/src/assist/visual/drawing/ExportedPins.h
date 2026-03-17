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

//NODE
class NodeExportedContainer : public NodeActionGui {
public:

    NodeExportedContainer()
        : m_id(this)
    {}

    void dragAction(NodeView * ) {}

    void resizeAction(NodeView * /*fw*/) {}

    void doubleClickAction(NodeView * /*fw*/) {}

    void drawTreeMenu(NodeView * ) {}

    void menuAction(NodeView * /*fw*/) {}

    ed::NodeId getId() const { return m_id;}

    void begin_draw_expanded(float x,float y) {
        // ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(1.0f,0.9f,0.8f,0.8f));
        ed::PushStyleColor(ed::StyleColor_GroupBorder, ImColor(0, 0, 0, 0));
        ed::PushStyleColor(ed::StyleColor_GroupBg, ImColor(0, 0, 0, 0));
        ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 1);
        ed::PushStyleVar(ed::StyleVar_PinBorderWidth,0);
        ed::PushStyleVar(ed::StyleVar_NodePadding,ImVec4(1,1,1,1));
        ed::PushStyleVar(ed::StyleVar_NodeRounding,3);
        ed::PushStyleVar(ed::StyleVar_PinBorderWidth,0);

        ed::BeginNode(getId()); // ID décalé pour éviter collision
        ed::SetNodePosition(getId(), ImVec2(x, y));
    }

    void end_draw_expanded() {
        ed::EndNode();
        // ed::PopStyleColor();

        ed::PopStyleColor();
        ed::PopStyleColor();
        ed::PopStyleVar();
        ed::PopStyleVar();
        ed::PopStyleVar();
        ed::PopStyleVar();
        ed::PopStyleVar();
    }

private:
    ed::NodeId m_id;

};


//PINS
class ExportedPinInput : public NodePinGui {
public:

    class NodePintInput : public NodeExportedContainer {
    public:

        NodePintInput(ExportedPinInput * p)
            : m_pin(p)
        {}

        void deleteNode() override { m_pin->unexport(); }

    private:
        ExportedPinInput * m_pin;
    };

    class ExternalSocketInput : public BaseSocket {
    public:

        ExternalSocketInput(ExportedPinInput * pin)
            : BaseSocket(pin)
            , m_pin(pin) {}

        void drawIcon() const override {
            auto s = m_pin->getInputSocket();
            if(s) s->drawIcon();
        }

        void drawExported() const {
            ed::BeginPin(getId(), ed::PinKind::Input);
            ImGui::Dummy(ImVec2(PIN_ICON_SIZE*0.5,PIN_ICON_SIZE));
            ed::EndPin();
        }

        const std::type_info& getTypeInfo() const override { return m_pin->getTypeInfo(); }

        SocketType type() const override { return INPUT; }

        unsigned getNbEvent() override { return 0; }

        void print_insight() override { m_pin->print_insight(); }

        bool canConnect(BaseSocket * p) override { return m_pin->getInputSocket()->canConnect(p); }

        void connect(BaseSocket * p) override { return m_pin->getInputSocket()->connect(p); }

        void disconnect(BaseSocket * p) override { return m_pin->getInputSocket()->disconnect(p); }

        void update_links() override {}

        core::BaseConnectable * getConnectable() override { return m_pin->getProxy()->getConnectable(); }

        void menuAction(NodeView * fw) { m_pin->menuAction(fw); }

    private:
        ExportedPinInput * m_pin;
    };

    class InternalSocketInput : public BaseSocket {
    public:

        InternalSocketInput(ExportedPinInput * pin)
            : BaseSocket(pin)
            , m_pin(pin)
        {}

        void drawIcon() const override {
            auto s = m_pin->getInputSocket();
            if(s) s->drawIcon();
        }

        void drawExported() const {
            ed::BeginPin(getId(), ed::PinKind::Output);
            ImGui::Dummy(ImVec2(PIN_ICON_SIZE*0.5,PIN_ICON_SIZE));
            ed::EndPin();
        }

        const std::type_info& getTypeInfo() const override { return m_pin->getTypeInfo(); }

        SocketType type() const override { return OUTPUT; }

        unsigned getNbEvent() override { return 0; }

        void print_insight() override { m_pin->print_insight(); }

        bool canConnect(BaseSocket * ) override { return false; }

        void connect(BaseSocket * ) override {}

        void disconnect(BaseSocket * ) override { m_pin->unexport(); }

        void update_links() override {}

        core::BaseConnectable * getConnectable() override { return m_pin->getProxy()->getConnectable(); }

        void menuAction(NodeView * fw) { m_pin->menuAction(fw); }

        core::ContainerContext * getContainerContext() override { return m_pin->getProxy()->getNodeContext(); }

    private:
        ExportedPinInput * m_pin;
    };

    ExportedPinInput(core::InputProxy * s)
        : m_owner(s)
        , m_socket_internal(this)
        , m_socket_external(this)
        , m_node(this)
    {
        m_internal_link = std::shared_ptr<LinkGui>(new LinkGui(getInputSocket(),&m_socket_internal));
        m_internal_link->setWidth(1);
        m_internal_link->setColor(ImVec4(0.1,0.1,0.1,0.6));
    }

    void unexport() { m_owner->unExport(); }

    void draw_expanded(NodeView * fw, float x,float y) {
        m_node.begin_draw_expanded(x,y);
        draw(fw,0);
        m_node.end_draw_expanded();
    }

    void draw_grouped(NodeView * fw, float x) { draw(fw,x); }

    core::InputProxy * getProxy() const { return m_owner; }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeMultiIterable<BaseSocket>()
                .addSingle(&m_socket_internal)
                .addSingle(&m_socket_external);
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

    void get_links(std::vector<LinkGui*> & links) override { links.push_back(m_internal_link.get());}

    bool isVisible() const { return true; }

    void setVisible(bool ) override {}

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

    BaseSocket * getInputSocket() {
        auto pin = NodeEditor::toPinGui(m_owner->getConnectable());
        if (pin) {
            for (auto s : pin->input_sockets()) {
                if (s->type() == INPUT) return s;
            }
        }
        return NULL;
    }

    BaseSocket * getParentSocket() {
        auto conn_ctx = m_owner->getConnectable()->getConnectableOwner()->getContainerContext();
        auto prox_ctx = m_owner->getNodeContext();

        if (conn_ctx == prox_ctx) return getInputSocket();

        while (conn_ctx && conn_ctx->getParent() != prox_ctx) conn_ctx = conn_ctx->getParent();
        auto parent_ctx = dynamic_cast<core::BaseNodeContext*>(conn_ctx);
        if (! parent_ctx) return NULL;

        auto pin = NodeEditor::toPinGui(parent_ctx->findExportedAsInput(m_owner->getConnectable()));
        if (pin) {
            for (auto s : pin->input_sockets()) {
                if (s->type() == INPUT) return s;
            }
        }
        return NULL;
    }

    NodeExportedContainer * getNode() { return &m_node; }

protected:
    core::InputProxy * m_owner;
    InternalSocketInput m_socket_internal;
    ExternalSocketInput m_socket_external;
    NodePintInput m_node;
    std::shared_ptr<LinkGui> m_internal_link;
    // std::vector<LinkGui> m_external_link;

    float do_draw(NodeView * fw,unsigned ) {
        auto p = ImGui::GetCursorPos();

        ImGui::SetCursorPos(p);
        m_socket_internal.drawIcon();

        ImGui::SetCursorPos(p);
        m_socket_external.drawExported();
        draw_hoover(fw);

        ImGui::SetCursorPos(ImVec2(p.x+PIN_ICON_SIZE*0.5,p.y));
        m_socket_internal.drawExported();
        draw_hoover(fw);

        return 40.0;
    }
};

class ExportedPinOutput : public NodePinGui {
public:

    class NodePintOutput : public NodeExportedContainer {
    public:

        NodePintOutput(ExportedPinOutput * p)
            : m_pin(p) {}

        void deleteNode() override { m_pin->unexport(); }

    private:
        ExportedPinOutput * m_pin;
    };

    class InternalSocketOutput : public BaseSocket {
    public:

        InternalSocketOutput(ExportedPinOutput * pin)
            : BaseSocket(pin)
            , m_pin(pin)
        {}

        void drawIcon() const override {
            auto s = m_pin->getOutputSocket();
            if(s) s->drawIcon();
        }

        void drawExported() const {
            ed::BeginPin(getId(), ed::PinKind::Input);
            ImGui::Dummy(ImVec2(PIN_ICON_SIZE*0.5,PIN_ICON_SIZE));
            ed::EndPin();
        }

        const std::type_info& getTypeInfo() const override { return m_pin->getTypeInfo(); }

        SocketType type() const override { return OUTPUT; }

        unsigned getNbEvent() override { return 0; }

        void print_insight() override  { m_pin->print_insight(); }

        bool canConnect(BaseSocket * ) override { return false; }

        void connect(BaseSocket * ) override {}

        void disconnect(BaseSocket * ) override { m_pin->unexport(); }

        void update_links() override {}

        core::BaseConnectable * getConnectable() override { return m_pin->getProxy()->getConnectable(); }

        void menuAction(NodeView * fw) { m_pin->menuAction(fw); }

        core::ContainerContext * getContainerContext() override { return m_pin->getProxy()->getNodeContext(); }

    private:
        ExportedPinOutput * m_pin;
    };

    class ExternalSocketOutput : public BaseSocket {
    public:

        ExternalSocketOutput(ExportedPinOutput * pin)
            : BaseSocket(pin)
            , m_pin(pin)
        {}

        void drawIcon() const override {
            auto s = m_pin->getOutputSocket();
            if(s) s->drawIcon();
        }

        void drawExported() const {
            ed::BeginPin(getId(), ed::PinKind::Output);
            ImGui::Dummy(ImVec2(PIN_ICON_SIZE*0.5,PIN_ICON_SIZE));
            ed::EndPin();
        }

        const std::type_info& getTypeInfo() const override { return m_pin->getTypeInfo(); }

        SocketType type() const override { return OUTPUT; }

        unsigned getNbEvent() override { return 0; }

        void print_insight() override { m_pin->print_insight(); }

        bool canConnect(BaseSocket * p) override { return m_pin->getOutputSocket()->canConnect(p); }

        void connect(BaseSocket * p) override { m_pin->getOutputSocket()->connect(p); }

        void disconnect(BaseSocket * p) override { m_pin->getOutputSocket()->disconnect(p); }

        void update_links() override {}

        core::BaseConnectable * getConnectable() override { return m_pin->getProxy()->getConnectable(); }

        void menuAction(NodeView * fw) { m_pin->menuAction(fw); }

    private:
        ExportedPinOutput * m_pin;
    };

    ExportedPinOutput(core::OutputProxy * s)
        : m_owner(s)
        , m_socket_external(this)
        , m_socket_internal(this)
        , m_node(this)
    {
        m_internal_link = std::shared_ptr<LinkGui>(new LinkGui(&m_socket_internal,getOutputSocket()));
        m_internal_link->setWidth(1);
        m_internal_link->setColor(ImVec4(0.1,0.1,0.1,0.6));
    }

    virtual ~ExportedPinOutput() {
        m_internal_link->disconnect();
    }

    void unexport() { m_owner->unExport(); }

    core::OutputProxy * getProxy() const { return m_owner; }

    void draw_expanded(NodeView * fw, float x,float y) {
        m_node.begin_draw_expanded(x,y);
        draw(fw,0);
        m_node.end_draw_expanded();
    }

    void draw_grouped(NodeView * fw, float x) { draw(fw,x); }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeMultiIterable<BaseSocket>()
                .addSingle(&m_socket_external)
                .addSingle(&m_socket_internal);
    }

    void get_links(std::vector<LinkGui*> & links) override { links.push_back(m_internal_link.get()); }

    bool isVisible() const { return true; }

    void setVisible(bool ) override {}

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

    BaseSocket * getOutputSocket() {
        auto pin = NodeEditor::toPinGui(m_owner->getConnectable());
        if (pin) {
            for (auto s : pin->output_sockets()) {
                if (s->type() == OUTPUT) return s;
            }
        }
        return NULL;
    }

    BaseSocket * getParentSocket() {
        auto conn_ctx = m_owner->getConnectable()->getConnectableOwner()->getContainerContext();
        auto prox_ctx = m_owner->getNodeContext();

        if (conn_ctx == prox_ctx) return getOutputSocket();

        while (conn_ctx && conn_ctx->getParent() != prox_ctx) conn_ctx = conn_ctx->getParent();
        auto parent_ctx = dynamic_cast<core::BaseNodeContext*>(conn_ctx);
        if (! parent_ctx) return NULL;

        auto pin = NodeEditor::toPinGui(parent_ctx->findExportedAsOutput(m_owner->getConnectable()));
        if (pin) {
            for (auto s : pin->input_sockets()) {
                if (s->type() == OUTPUT) return s;
            }
        }
        return NULL;
    }

    NodeExportedContainer * getNode() { return &m_node; }

protected:
    core::OutputProxy * m_owner;
    ExternalSocketOutput m_socket_external;
    InternalSocketOutput m_socket_internal;
    NodePintOutput m_node;
    std::shared_ptr<LinkGui> m_internal_link;
    // std::vector<LinkGui> m_external_link;

    float do_draw(NodeView * fw,unsigned x) {
        auto p = ImGui::GetCursorPos() + ImVec2(x,0);

        ImGui::SetCursorPos(p);
        m_socket_internal.drawIcon();

        ImGui::SetCursorPos(p);
        m_socket_internal.drawExported();
        draw_hoover(fw);
        ImGui::SetCursorPos(ImVec2(p.x+PIN_ICON_SIZE*0.5,p.y));
        m_socket_external.drawExported();
        draw_hoover(fw);

        return 40.0;
    }
};

//PINS
class MultiplexExportedPinInput : public NodePinGui {
public:

    class InternalSocketInput : public BaseSocket {
    public:

        InternalSocketInput(MultiplexExportedPinInput * pin)
            : BaseSocket(pin)
            , m_pin(pin)
        {}

        void drawIcon() const override {}

        void drawExported() const {
            ed::BeginPin(getId(), ed::PinKind::Input);
            ImGui::Dummy(ImVec2(PIN_ICON_SIZE*0.5,PIN_ICON_SIZE));
            ed::EndPin();
        }

        const std::type_info& getTypeInfo() const override { return m_pin->getTypeInfo(); }

        SocketType type() const override { return OUTPUT; }

        unsigned getNbEvent() override { return 0; }

        void print_insight() override  { m_pin->print_insight(); }

        bool canConnect(BaseSocket * ) override { return false; }

        void connect(BaseSocket * ) override {}

        void disconnect(BaseSocket * ) override { }

        void update_links() override {}

        core::BaseConnectable * getConnectable() override { return m_pin->getMultiplex(); }

        void menuAction(NodeView * fw) { m_pin->menuAction(fw); }

        core::ContainerContext * getContainerContext() override { return m_pin->getMultiplex()->getNodeContext(); }

    private:
        MultiplexExportedPinInput * m_pin;
    };

    class ExternalSocketInput : public BaseSocket {
    public:

        ExternalSocketInput(MultiplexExportedPinInput * pin)
            : BaseSocket(pin)
            , m_pin(pin)
        {}

        void drawIcon() const override {}

        void drawExported() const {
            ed::BeginPin(getId(), ed::PinKind::Output);
            ImGui::Dummy(ImVec2(PIN_ICON_SIZE*0.5,PIN_ICON_SIZE));
            ed::EndPin();
        }

        const std::type_info& getTypeInfo() const override { return m_pin->getTypeInfo(); }

        SocketType type() const override { return OUTPUT; }

        unsigned getNbEvent() override { return 0; }

        void print_insight() override { m_pin->print_insight(); }

        bool canConnect(BaseSocket * p) override { return false; } //m_pin->getInputSocket()->canConnect(p); }

        void connect(BaseSocket * p) override { } //m_pin->getInputSocket()->connect(p); }

        void disconnect(BaseSocket * p) override { } //m_pin->getInputSocket()->disconnect(p); }

        void update_links() override {}

        core::BaseConnectable * getConnectable() override { return m_pin->getMultiplex(); }

        void menuAction(NodeView * fw) { m_pin->menuAction(fw); }

    private:
        MultiplexExportedPinInput * m_pin;
    };

    MultiplexExportedPinInput(core::BaseMultiplexAccessorInput * s)
        : m_owner(s)
        , m_socket_external(this)
        , m_socket_internal(this)
    {}

    void draw_expanded(NodeView * fw, float x,float y) {
        m_node.begin_draw_expanded(x,y);
        draw(fw,0);
        m_node.end_draw_expanded();
    }

    void draw_grouped(NodeView * fw, float x) { draw(fw,x); }

    core::BaseMultiplexAccessorInput * getMultiplex() const { return m_owner; }

    // void gather_sockets(std::vector<BaseSocket*> & sockets) override {
    // sockets.push_back(&m_socket_exported);
    // sockets.push_back(&m_socket_internal);
    // }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeMultiIterable<BaseSocket>()
                .addSingle(&m_socket_external)
                .addSingle(&m_socket_internal);
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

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

    bool isVisible() const { return true; }

    void setVisible(bool ) override {}

    const char * getName() const override { return getMultiplex()->getName(); }

    void drawIcon();

protected:
    core::BaseMultiplexAccessorInput * m_owner;
    ExternalSocketInput m_socket_external;
    InternalSocketInput m_socket_internal;
    NodeExportedContainer m_node;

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
};

class MultiplexExportedPinOutput : public NodePinGui {
public:

    class InternalSocketOutput : public BaseSocket {
    public:

        InternalSocketOutput(MultiplexExportedPinOutput * pin)
            : BaseSocket(pin)
            , m_pin(pin)
        {}

        void drawIcon() const override {}

        void drawExported() const {
            ed::BeginPin(getId(), ed::PinKind::Input);
            ImGui::Dummy(ImVec2(PIN_ICON_SIZE*0.5,PIN_ICON_SIZE));
            ed::EndPin();
        }

        const std::type_info& getTypeInfo() const override { return m_pin->getTypeInfo(); }

        SocketType type() const override { return OUTPUT; }

        unsigned getNbEvent() override { return 0; }

        void print_insight() override  { m_pin->print_insight(); }

        bool canConnect(BaseSocket * ) override { return false; }

        void connect(BaseSocket * ) override {}

        void disconnect(BaseSocket * ) override { }

        void update_links() override {}

        core::BaseConnectable * getConnectable() override { return m_pin->getMultiplex(); }

        void menuAction(NodeView * fw) { m_pin->menuAction(fw); }

        core::ContainerContext * getContainerContext() override { return m_pin->getMultiplex()->getNodeContext(); }

    private:
        MultiplexExportedPinOutput * m_pin;
    };

    class ExternalSocketOutput : public BaseSocket {
    public:

        ExternalSocketOutput(MultiplexExportedPinOutput * pin)
            : BaseSocket(pin)
            , m_pin(pin)
        {}

        void drawIcon() const override {}

        void drawExported() const {
            ed::BeginPin(getId(), ed::PinKind::Output);
            ImGui::Dummy(ImVec2(PIN_ICON_SIZE*0.5,PIN_ICON_SIZE));
            ed::EndPin();
        }

        const std::type_info& getTypeInfo() const override { return m_pin->getTypeInfo(); }

        SocketType type() const override { return OUTPUT; }

        unsigned getNbEvent() override { return 0; }

        void print_insight() override { m_pin->print_insight(); }

        bool canConnect(BaseSocket * p) override { return false; }//return m_pin->getOutputSocket()->canConnect(p); }

        void connect(BaseSocket * p) override { } //m_pin->getOutputSocket()->connect(p); }

        void disconnect(BaseSocket * p) override { } //m_pin->getOutputSocket()->disconnect(p); }

        void update_links() override {}

        core::BaseConnectable * getConnectable() override { return m_pin->getMultiplex(); }

        void menuAction(NodeView * fw) { m_pin->menuAction(fw); }


    private:
        MultiplexExportedPinOutput * m_pin;
    };

    MultiplexExportedPinOutput(core::BaseMultiplexAccessorOutput * s)
        : m_owner(s)
        , m_socket_external(this)
        , m_socket_internal(this)
    {}

    core::BaseMultiplexAccessorOutput * getMultiplex() const { return m_owner; }

    void draw_expanded(NodeView * fw, float x,float y) {
        m_node.begin_draw_expanded(x,y);
        draw(fw,0);
        m_node.end_draw_expanded();
    }

    void draw_grouped(NodeView * fw, float x) {
        draw(fw,x);
    }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeMultiIterable<BaseSocket>()
                .addSingle(&m_socket_external)
                .addSingle(&m_socket_internal);
    }

    void get_links(std::vector<LinkGui*> & links) override {
        // m_socket_exported.update_links();
        // m_socket_exported.get_links(links);

        // m_socket_internal.update_links();
        // m_socket_internal.get_links(links);
    }

    bool isVisible() const { return true; }

    void setVisible(bool ) override {}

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

protected:
    core::BaseMultiplexAccessorOutput * m_owner;
    ExternalSocketOutput m_socket_external;
    InternalSocketOutput m_socket_internal;
    NodeExportedContainer m_node;

    float do_draw(NodeView * fw,unsigned x) {
        auto p = ImGui::GetCursorPos() + ImVec2(x,0);

        ImGui::SetCursorPos(p);
        m_socket_internal.drawIcon();

        ImGui::SetCursorPos(p);
        m_socket_internal.drawExported();
        draw_hoover(fw);
        ImGui::SetCursorPos(ImVec2(p.x+PIN_ICON_SIZE*0.5,p.y));
        m_socket_external.drawExported();
        draw_hoover(fw);

        return 40.0;
    }
};


}

