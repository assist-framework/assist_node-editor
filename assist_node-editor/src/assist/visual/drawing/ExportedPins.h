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

    typedef std::shared_ptr<NodeActionGui> SPtr;

    void dragAction(NodeView * ) {}

    void resizeAction(NodeView * /*fw*/) {}

    void doubleClickAction(NodeView * /*fw*/) {}

    void drawTreeMenu(NodeView * ) {}

    void menuAction(NodeView * /*fw*/) {}

    ed::NodeId getId() const { return m_id;}

    void draw_expanded(NodeView * fw, NodePinGui * pin, float x,float y) {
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
        pin->draw(fw,0);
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

        void disconnect(BaseSocket * ) override {}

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
    {
        m_internal_link = std::shared_ptr<LinkGui>(new LinkGui(getInputSocket(),&m_socket_internal));
    }

    void draw_expanded(NodeView * fw, float x,float y) {
        m_node.draw_expanded(fw,this,x,y);
    }

    core::InputProxy * getProxy() const { return m_owner; }


    Iterable<BaseSocket> input_sockets() override {
        return core::makeMultiIterable<BaseSocket>()
                     .addSingle(&m_socket_internal)
                     .addSingle(&m_socket_external);
    }

    Iterable<BaseSocket> output_sockets() override {
       return core::makeEmptyIterable<BaseSocket>();
    }

    void get_links(std::vector<LinkGui*> & links) override {
        // auto s = getInputSocket();
        // if (!s) return;

        // // Construire la liste des liens attendus
        // std::vector<std::pair<BaseSocket*, BaseSocket*>> expectedConnections;
        // for (LinkGui* l : links) {
        //     if (l->getInputSocket() == s)
        //         expectedConnections.emplace_back(&m_socket_exported,l->getOutputSocket());
        //     else if (l->getOutputSocket() == s)
        //         expectedConnections.emplace_back(l->getInputSocket(),&m_socket_exported);
        // }

        // // Supprimer ceux qui n'existent plus
        // m_external_link.erase(
        //     std::remove_if(m_external_link.begin(),
        //                    m_external_link.end(),
        //                    [&](const LinkGui& existing)
        //                    {
        //                        auto it = std::find_if(
        //                            expectedConnections.begin(),
        //                            expectedConnections.end(),
        //                            [&](const auto& conn) {
        //                                return existing.getInputSocket() == conn.first &&
        //                                       existing.getOutputSocket() == conn.second;
        //                            });

        //                        return it == expectedConnections.end();
        //                    }),
        //     m_external_link.end()
        // );

        // // Ajouter ceux qui n'existent pas encore
        // for (const auto& conn : expectedConnections) {
        //     auto it = std::find_if(
        //         m_external_link.begin(),
        //         m_external_link.end(),
        //         [&](const LinkGui& existing) {
        //             return existing.getInputSocket() == conn.first &&
        //                    existing.getOutputSocket() == conn.second;
        //         });

        //     if (it == m_external_link.end()) {
        //         m_external_link.push_back(LinkGui(conn.first, conn.second));
        //     }
        // }

        // // Remplir le vecteur de sortie
        // for (auto& l : m_external_link)
        //     links.push_back(&l);

        links.push_back(m_internal_link.get());
    }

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
        //


        // ImGui::EndPopup();

        // std::string originalName = s->getName();

        // if (! s->type()) {
        //     bool exported = m_exported_inputs.count(s);

        //     ImGuiDir dir = exported ? ImGuiDir_Left : ImGuiDir_None;
        //     if (ImGui::ArrowButton("##in", dir)) {
        //         if (exported) m_exported_inputs.erase(s);
        //         else {
        //             std::shared_ptr<GroupExportedNode> pin(new GroupExportedNode(s));
        //             pin->setName(makeUniqueName(originalName));
        //             m_exported_inputs[s] = pin;
        //         }
        //     }
        // } else {
        //     ImGui::Dummy(ImVec2(arrowWidth, arrowWidth));
        // }

        // ImGui::SameLine();
        // ImGui::PushItemWidth(maxNameWidth);
        // std::string edited_name;
        // if (m_exported_inputs.count(s)) {
        //     std::string user_input = m_exported_inputs[s]->getName();
        //     if (ImGui::InputText("##name", &user_input, ImGuiInputTextFlags_EnterReturnsTrue)) {
        //         if (! nameExists(user_input)) {
        //             m_exported_inputs[s]->setName(user_input);
        //         }
        //     }
        //     edited_name = m_exported_inputs[s]->getName();
        // } else if (m_exported_outputs.count(s)) {
        //     std::string user_input = m_exported_outputs[s]->getName();
        //     if (ImGui::InputText("##name", &user_input, ImGuiInputTextFlags_EnterReturnsTrue)) {
        //         if (! nameExists(user_input)) {
        //             m_exported_outputs[s]->setName(user_input);
        //         }
        //     }
        //     edited_name = m_exported_outputs[s]->getName();
        // } else {
        //     // ImGui::PushTextWrapPos(maxNameWidth);
        //     // ImGui::TextUnformatted(originalName);
        //     // ImGui::PopTextWrapPos();
        //     ImGui::BeginDisabled();
        //     ImGui::InputText("##readonly", &originalName,ImGuiInputTextFlags_ReadOnly);
        //     ImGui::EndDisabled();
        //     // ImGui::TextUnformatted(originalName);
        //     // ImGui::SameLine();
        //     // ImGui::Dummy(ImVec2(maxNameWidth, 0));
        // }
        // ImGui::PopItemWidth();
        // ImGui::SameLine();

        // if (s->type()) {
        //     ImGui::PushID(s);
        //     bool exported = m_exported_outputs.count(s);
        //     ImGuiDir dir = exported ? ImGuiDir_Right : ImGuiDir_None;
        //     if (ImGui::ArrowButton("##out", dir)) {
        //         if (exported) m_exported_outputs.erase(s);
        //         else {
        //             std::shared_ptr<GroupExportedNode> pin(new GroupExportedNode(s,this));
        //             m_exported_outputs[s] = pin;
        //         }
        //     }
        //     ImGui::PopID();
        // } else {
        //     ImGui::Dummy(ImVec2(arrowWidth, arrowWidth));
        // }

        // if (edited_name.size() && edited_name != originalName) {
        //     ImGui::SameLine();

        //     ImGui::TextDisabled("%s", originalName.c_str());
        // }
    }

    // bool canConnect_internal(BaseSocket * p) { return false; }

    // void connect_internal(BaseSocket * p) {  }

    // void disconnect_internal(BaseSocket * p) {  }

    // bool canConnect_external(BaseSocket * p) {

    // }

    // void connect_external(BaseSocket * p) {  }

    // void disconnect_external(BaseSocket * p) {  }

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

protected:
    core::InputProxy * m_owner;
    InternalSocketInput m_socket_internal;
    ExternalSocketInput m_socket_external;
    NodeExportedContainer m_node;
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

        void disconnect(BaseSocket * ) override {}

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

        // core::ContainerContext * getContainerContext() override { return m_pin->getAccessor()->getNodeContext(); }

    private:
        ExportedPinOutput * m_pin;
    };

    ExportedPinOutput(core::OutputProxy * s)
    : m_owner(s)
    , m_socket_external(this)
    , m_socket_internal(this)
    {
        m_internal_link = std::shared_ptr<LinkGui>(new LinkGui(&m_socket_internal,getOutputSocket()));
    }

    virtual ~ExportedPinOutput() {
        m_internal_link->disconnect();
    }

    core::OutputProxy * getProxy() const { return m_owner; }

    void draw_expanded(NodeView * fw, float x,float y) {
        m_node.draw_expanded(fw,this,x,y);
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
        // auto s = getOutputSocket();
        // if(! s) return;
        // // Construire la liste des liens attendus
        // std::vector<std::pair<BaseSocket*, BaseSocket*>> expectedConnections;
        // for (LinkGui* l : links) {
        //     if (l->getInputSocket() == s)
        //         expectedConnections.emplace_back(&m_socket_exported,l->getOutputSocket());
        //     else if (l->getOutputSocket() == s)
        //         expectedConnections.emplace_back(l->getInputSocket(),&m_socket_exported);
        // }

        // // Supprimer ceux qui n'existent plus
        // m_external_link.erase(
        //     std::remove_if(m_external_link.begin(),
        //                    m_external_link.end(),
        //                    [&](const LinkGui& existing)
        //                    {
        //                        auto it = std::find_if(
        //                            expectedConnections.begin(),
        //                            expectedConnections.end(),
        //                            [&](const auto& conn) {
        //                                return existing.getInputSocket() == conn.first &&
        //                                       existing.getOutputSocket() == conn.second;
        //                            });

        //                        return it == expectedConnections.end();
        //                    }),
        //     m_external_link.end()
        // );

        // // Ajouter ceux qui n'existent pas encore
        // for (const auto& conn : expectedConnections) {
        //     auto it = std::find_if(
        //         m_external_link.begin(),
        //         m_external_link.end(),
        //         [&](const LinkGui& existing) {
        //             return existing.getInputSocket() == conn.first &&
        //                    existing.getOutputSocket() == conn.second;
        //         });

        //     if (it == m_external_link.end()) {
        //         m_external_link.push_back(LinkGui(conn.first, conn.second));
        //     }
        // }

        // // Remplir le vecteur de sortie
        // for (auto& l : m_external_link)
        //     links.push_back(&l);

        links.push_back(m_internal_link.get());
    }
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

protected:
    core::OutputProxy * m_owner;
    ExternalSocketOutput m_socket_external;
    InternalSocketOutput m_socket_internal;
    NodeExportedContainer m_node;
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

////PINS
//class MultiplexExportedPinInput : public NodePinGui {
//public:

//    class InternalSocketInput : public BaseSocket {
//    public:

//        InternalSocketInput(MultiplexExportedPinInput * pin)
//        : BaseSocket(pin)
//        , m_pin(pin)
//        {
//            for (auto a : m_pin->getAccessor()->getInputConnectable()) {
//                auto wrapper = NodeEditor::toPinGui(a);

//                std::vector<BaseSocket*> sockets;
//                wrapper->gather_sockets(sockets);

//                for (auto s : sockets) {
//                    if (s->type() == INPUT) {
//                        m_links.push_back(std::shared_ptr<LinkGui>(new LinkGui(s,this)));
//                    }
//                }
//            }
//        }

//        void drawIcon() const override {}

//        const std::type_info& getTypeInfo() const override { return m_pin->getTypeInfo(); }

//        SocketType type() const override { return OUTPUT; }

//        unsigned getNbEvent() override { return 0; }

//        void print_insight() override {
//            ImGui::Text("%s : %s",getName(),core::helper::NameDecoder::decodeFullName(m_pin->getTypeInfo()).c_str());
//            for (core::BaseConnectable* c : m_pin->getAccessor()->getConnectable()) {
//                ImGui::Text(" - %s",c->getConnectableOwner()->getConnectablePath(c->getName()).c_str());
//            }
//        }

//        bool canConnect(BaseSocket * p) override {
//    //        return m_socket->canConnect(p) || p->canConnect(m_socket);
//            return false;
//        }

//        void connect(BaseSocket * p) override {
//    //        m_socket->connect(p); // this socket is not know from other socket they should always reject connections
//    //        p->connect(m_socket); // here we try both sides
//        }

//        void disconnect(BaseSocket * p) override {
//    //        m_socket->disconnect(p);
//    //        p->disconnect(m_socket);
//        }

//        void update_links() override {}

//        core::BaseConnectable * getConnectable() override { return m_pin->getAccessor(); }

//        void externalDraw(NodeView * ) {
//            ed::BeginPin(m_ID, ed::PinKind::Output);
//                ImGui::Dummy(ImVec2(PIN_ICON_SIZE*0.5,PIN_ICON_SIZE));
//            ed::EndPin();
//        }

//        void menuAction(NodeView * /*fw*/) {}


//    private:
//        MultiplexExportedPinInput * m_pin;
//    };

//    class ExportedSocketInput : public BaseSocket {
//    public:

//        ExportedSocketInput(MultiplexExportedPinInput * pin)
//        : BaseSocket(pin)
//        , m_pin(pin)
//        {}

//        void drawIcon() const override {
//            if (m_pin->getAccessor()->getInputConnectable().size() == 1) {
//                auto c = *(m_pin->getAccessor()->getInputConnectable().begin());
//                auto pin = NodeEditor::toPinGui(c);
//                if (pin) {
//                    std::vector<BaseSocket*> sockets;
//                    pin->gather_sockets(sockets);
//                    for (auto s : sockets) {
//                        if (s->type() == INPUT) s->drawIcon();
//                    }
//                }
//            } else {
//                ImGui::Dummy(ImVec2(0,0));
//            }
//        }

//        const std::type_info& getTypeInfo() const override { return m_pin->getTypeInfo(); }

//        SocketType type() const override { return INPUT; }

//        unsigned getNbEvent() override { return 0; }

//        void print_insight() override {
//            ImGui::Text("%s : %s",getName(),core::helper::NameDecoder::decodeFullName(m_pin->getTypeInfo()).c_str());
//            for (core::BaseConnectable* c : m_pin->getAccessor()->getConnectable()) {
//                ImGui::Text(" - %s",c->getConnectableOwner()->getConnectablePath(c->getName()).c_str());
//            }
//        }

//        bool canConnect(BaseSocket * p) override {
//            return true;
//    //        return m_socket->canConnect(p) || p->canConnect(m_socket);
//            return false;
//        }

//        void connect(BaseSocket * p) override {
//    //        m_socket->connect(p); // this socket is not know from other socket they should always reject connections
//    //        p->connect(m_socket); // here we try both sides
//        }

//        void disconnect(BaseSocket * p) override {
//    //        m_socket->disconnect(p);
//    //        p->disconnect(m_socket);
//        }

//        void update_links() override {}

//        core::BaseConnectable * getConnectable() override { return m_pin->getAccessor(); }

//        void externalDraw(NodeView * fw) {
//            ed::BeginPin(m_ID, ed::PinKind::Input);
//                ImGui::Dummy(ImVec2(PIN_ICON_SIZE*0.5,PIN_ICON_SIZE));
//            ed::EndPin();

//            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
//                ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
//                fw->draw_tool_tip(this,[this](){ print_insight(); });
//            }
//        }

//        void menuAction(NodeView * /*fw*/) {
//            // if (!ImGui::BeginPopup("Node Menu"))
//            //     return;

//            if (ImGui::BeginPopup("Pin Menu")) {
//    //            std::string user_input = m_pin->getName();
//                // if (ImGui::InputText("##name", &user_input, ImGuiInputTextFlags_EnterReturnsTrue)) {
//                //     m_pin->setName(user_input);
//                // }
//                ImGui::TextDisabled("(name= %s)", getName());
//                ImGui::TextDisabled("(origin= %s)", m_pin->getName());

//                ImGui::EndPopup();
//            }
//            //


//            // ImGui::EndPopup();

//            // std::string originalName = s->getName();

//            // if (! s->type()) {
//            //     bool exported = m_exported_inputs.count(s);

//            //     ImGuiDir dir = exported ? ImGuiDir_Left : ImGuiDir_None;
//            //     if (ImGui::ArrowButton("##in", dir)) {
//            //         if (exported) m_exported_inputs.erase(s);
//            //         else {
//            //             std::shared_ptr<GroupExportedNode> pin(new GroupExportedNode(s));
//            //             pin->setName(makeUniqueName(originalName));
//            //             m_exported_inputs[s] = pin;
//            //         }
//            //     }
//            // } else {
//            //     ImGui::Dummy(ImVec2(arrowWidth, arrowWidth));
//            // }

//            // ImGui::SameLine();
//            // ImGui::PushItemWidth(maxNameWidth);
//            // std::string edited_name;
//            // if (m_exported_inputs.count(s)) {
//            //     std::string user_input = m_exported_inputs[s]->getName();
//            //     if (ImGui::InputText("##name", &user_input, ImGuiInputTextFlags_EnterReturnsTrue)) {
//            //         if (! nameExists(user_input)) {
//            //             m_exported_inputs[s]->setName(user_input);
//            //         }
//            //     }
//            //     edited_name = m_exported_inputs[s]->getName();
//            // } else if (m_exported_outputs.count(s)) {
//            //     std::string user_input = m_exported_outputs[s]->getName();
//            //     if (ImGui::InputText("##name", &user_input, ImGuiInputTextFlags_EnterReturnsTrue)) {
//            //         if (! nameExists(user_input)) {
//            //             m_exported_outputs[s]->setName(user_input);
//            //         }
//            //     }
//            //     edited_name = m_exported_outputs[s]->getName();
//            // } else {
//            //     // ImGui::PushTextWrapPos(maxNameWidth);
//            //     // ImGui::TextUnformatted(originalName);
//            //     // ImGui::PopTextWrapPos();
//            //     ImGui::BeginDisabled();
//            //     ImGui::InputText("##readonly", &originalName,ImGuiInputTextFlags_ReadOnly);
//            //     ImGui::EndDisabled();
//            //     // ImGui::TextUnformatted(originalName);
//            //     // ImGui::SameLine();
//            //     // ImGui::Dummy(ImVec2(maxNameWidth, 0));
//            // }
//            // ImGui::PopItemWidth();
//            // ImGui::SameLine();

//            // if (s->type()) {
//            //     ImGui::PushID(s);
//            //     bool exported = m_exported_outputs.count(s);

//            //     ImGuiDir dir = exported ? ImGuiDir_Right : ImGuiDir_None;
//            //     if (ImGui::ArrowButton("##out", dir)) {
//            //         if (exported) m_exported_outputs.erase(s);
//            //         else {
//            //             std::shared_ptr<GroupExportedNode> pin(new GroupExportedNode(s,this));
//            //             m_exported_outputs[s] = pin;
//            //         }
//            //     }
//            //     ImGui::PopID();
//            // } else {
//            //     ImGui::Dummy(ImVec2(arrowWidth, arrowWidth));
//            // }

//            // if (edited_name.size() && edited_name != originalName) {
//            //     ImGui::SameLine();

//            //     ImGui::TextDisabled("%s", originalName.c_str());
//            // }
//        }

//    private:
//        MultiplexExportedPinInput * m_pin;
//    };

//    MultiplexExportedPinInput(core::BaseBlockAccessorInput * s)
//    : m_owner(s)
//    , m_socket_exported(this)
//    , m_socket_internal(this)
//    {}

//    void draw_expanded(NodeView * fw, float x,float y) {
//        m_node.draw_expanded(fw,this,x,y);
//    }

//    core::BaseBlockAccessorInput * getAccessor() const { return m_owner; }

//    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
//        sockets.push_back(&m_socket_exported);
//        sockets.push_back(&m_socket_internal);
//    }

//    void get_links(std::vector<LinkGui*> & links) override {
//        m_socket_exported.update_links();
//        m_socket_exported.get_links(links);

//        m_socket_internal.update_links();
//        m_socket_internal.get_links(links);
//    }

//    bool isVisible() const { return true; }

//    void setVisible(bool ) override {}

//    const char * getName() const override { return getAccessor()->getName(); }

//protected:
//    core::BaseBlockAccessorInput * m_owner;
//    ExportedSocketInput m_socket_exported;
//    InternalSocketInput m_socket_internal;
//    NodeExportedContainer m_node;

//    float do_draw(NodeView * fw,unsigned ) {
//        auto p = ImGui::GetCursorPos();
//        m_socket_exported.drawIcon();

//        ImGui::SetCursorPos(p); m_socket_exported.externalDraw(fw);
//        ImGui::SetCursorPos(ImVec2(p.x+PIN_ICON_SIZE*0.5,p.y)); m_socket_internal.externalDraw(fw);
//        return 40.0;
//    }
//};

//class MultiplexExportedPinOutput : public NodePinGui {
//public:

//    class InternalSocketOutput : public BaseSocket {
//    public:

//        InternalSocketOutput(MultiplexExportedPinOutput * pin)
//        : BaseSocket(pin)
//        , m_pin(pin)
//        {
//            for (auto a : m_pin->getAccessor()->getOutputConnectable()) {
//                auto wrapper = NodeEditor::toPinGui(a);

//                std::vector<BaseSocket*> sockets;
//                wrapper->gather_sockets(sockets);

//                for (auto s : sockets) {
//                    if (s->type() == OUTPUT) {
//                        m_links.push_back(std::shared_ptr<LinkGui>(new LinkGui(this,s)));
//                    }
//                }
//            }
//        }

//        void drawIcon() const override { ImGui::Dummy(ImVec2(PIN_ICON_SIZE*0.5,PIN_ICON_SIZE)); }

//        const std::type_info& getTypeInfo() const override { return m_pin->getTypeInfo(); }

//        SocketType type() const override { return OUTPUT; }

//        unsigned getNbEvent() override { return 0; }

//        void print_insight() override {
//            ImGui::Text("%s : %s",getName(),core::helper::NameDecoder::decodeFullName(m_pin->getTypeInfo()).c_str());
//            for (core::BaseConnectable* c : m_pin->getAccessor()->getConnectable()) {
//                ImGui::Text(" - %s",c->getConnectableOwner()->getConnectablePath(c->getName()).c_str());
//            }
//        }

//        bool canConnect(BaseSocket * p) override {
//    //        return m_socket->canConnect(p) || p->canConnect(m_socket);
//            return false;
//        }

//        void connect(BaseSocket * p) override {
//    //        m_socket->connect(p); // this socket is not know from other socket they should always reject connections
//    //        p->connect(m_socket); // here we try both sides
//        }

//        void disconnect(BaseSocket * p) override {
//    //        m_socket->disconnect(p);
//    //        p->disconnect(m_socket);
//        }

//        void update_links() override {}

//        core::BaseConnectable * getConnectable() override { return m_pin->getAccessor(); }

//        void externalDraw(NodeView * ) {
//            ed::BeginPin(m_ID, ed::PinKind::Input);
//                drawIcon();
//            ed::EndPin();
//        }

//        void menuAction(NodeView * /*fw*/) {}


//    private:
//        MultiplexExportedPinOutput * m_pin;
//    };

//    class ExportedSocketOutput : public BaseSocket {
//    public:

//        ExportedSocketOutput(MultiplexExportedPinOutput * pin)
//        : BaseSocket(pin)
//    //    , m_socket(s)
//        , m_pin(pin)
//        {}

//        void drawIcon() const override {
//            if (m_pin->getAccessor()->getOutputConnectable().size() == 1) {
//                auto c = *(m_pin->getAccessor()->getOutputConnectable().begin());
//                auto pin = NodeEditor::toPinGui(c);
//                if (pin) {
//                    std::vector<BaseSocket*> sockets;
//                    pin->gather_sockets(sockets);
//                    for (auto s : sockets) {
//                        if (s->type() == OUTPUT) s->drawIcon();
//                    }
//                }
//            } else {
//                ImGui::Dummy(ImVec2(0,0));
//            }
//        }

//        const std::type_info& getTypeInfo() const override { return m_pin->getTypeInfo(); }

//        SocketType type() const override { return OUTPUT; }

//        unsigned getNbEvent() override { return 0; }

//        void print_insight() override {
//            ImGui::Text("%s : %s",getName(),core::helper::NameDecoder::decodeFullName(m_pin->getTypeInfo()).c_str());
//            for (core::BaseConnectable* c : m_pin->getAccessor()->getConnectable()) {
//                ImGui::Text(" - %s",c->getConnectableOwner()->getConnectablePath(c->getName()).c_str());
//            }
//        }

//        bool canConnect(BaseSocket * p) override {
//    //        return m_socket->canConnect(p) || p->canConnect(m_socket);
//            return false;
//        }

//        void connect(BaseSocket * p) override {
//    //        m_socket->connect(p); // this socket is not know from other socket they should always reject connections
//    //        p->connect(m_socket); // here we try both sides
//        }

//        void disconnect(BaseSocket * p) override {
//    //        m_socket->disconnect(p);
//    //        p->disconnect(m_socket);
//        }

//        void update_links() override {}

//        core::BaseConnectable * getConnectable() override { return m_pin->getAccessor(); }

//        void externalDraw(NodeView * fw) {
//            ed::BeginPin(m_ID, ed::PinKind::Input);
//                drawIcon();
//            ed::EndPin();

//            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
//                ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
//                fw->draw_tool_tip(this,[this](){ print_insight(); });
//            }
//        }

//        void menuAction(NodeView * /*fw*/) {}


//    private:
//        MultiplexExportedPinOutput * m_pin;
//    };

//    MultiplexExportedPinOutput(core::BaseBlockAccessorOutput * s)
//    : m_owner(s)
//    , m_socket_exported(this)
//    , m_socket_internal(this)
//    {}

//    core::BaseBlockAccessorOutput * getAccessor() const { return m_owner; }

//    void draw_expanded(NodeView * fw, float x,float y) {
//        m_node.draw_expanded(fw,this,x,y);
//    }

//    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
//        sockets.push_back(&m_socket_exported);
//        sockets.push_back(&m_socket_internal);
//    }

//    void get_links(std::vector<LinkGui*> & links) override {
//        m_socket_exported.update_links();
//        m_socket_exported.get_links(links);

//        m_socket_internal.update_links();
//        m_socket_internal.get_links(links);
//    }
//    bool isVisible() const { return true; }

//    void setVisible(bool ) override {}

//    const char * getName() const override { return getAccessor()->getName(); }


//protected:
//    core::BaseBlockAccessorOutput * m_owner;
//    ExportedSocketOutput m_socket_exported;
//    InternalSocketOutput m_socket_internal;
//    NodeExportedContainer m_node;

//    float do_draw(NodeView * fw,unsigned x) {
//        auto p = ImGui::GetCursorPos() + ImVec2(x,0);

//        ImGui::SetCursorPos(p); m_socket_exported.externalDraw(fw);
//        ImGui::SetCursorPos(ImVec2(p.x+PIN_ICON_SIZE*0.5,p.y)); m_socket_internal.externalDraw(fw);
//        return 40.0;
//    }
//};


}

