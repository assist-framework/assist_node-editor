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

class BaseExportedPin : public NodePinGui {
public:

    // virtual void setName(const std::string & n) = 0;

    virtual void draw_expanded(NodeView * fw, float x,float y) = 0;

    void gather_sockets(std::vector<BaseSocket*> & /*sockets*/) {}

    void get_links(std::vector<LinkGui*> & /*links*/) {}

    bool isVisible() const { return true; }

    void setVisible(bool ) override {}

    const char * getName() const override {
        return getAccessor()->getName();
    }

    virtual core::BaseBlockAccessor * getAccessor() const = 0;

};


//SOCKETS

class ExportedSocket : public BaseSocket {
public:

    ExportedSocket(BaseSocket * s,BaseExportedPin * pin)
    : BaseSocket(pin)
    , m_socket(s)
    , m_pin(pin)
    {}

    void drawIcon() const override { m_socket->drawIcon(); }

    const std::type_info& getTypeInfo() const override { return m_socket->getTypeInfo(); }

    SocketType type() const override { return m_socket->type(); }

    unsigned getNbEvent() override { return m_socket->getNbEvent(); }

    void print_insight() override {
        ImGui::Text("%s : %s",getName(),core::helper::NameDecoder::decodeFullName(m_pin->getTypeInfo()).c_str());
        for (core::BaseConnectable* c : m_pin->getAccessor()->getConnectable()) {
            ImGui::Text(" - %s",c->getConnectableOwner()->getConnectablePath(c->getName()).c_str());
        }
    }

    bool canConnect(BaseSocket * p) override {
        return m_socket->canConnect(p) || p->canConnect(m_socket);
    }

    void connect(BaseSocket * p) override {
        m_socket->connect(p); // this socket is not know from other socket they should always reject connections
        p->connect(m_socket); // here we try both sides
    }

    void disconnect(BaseSocket * p) override {
        m_socket->disconnect(p);
        p->disconnect(m_socket);
    }

    void update_links() override {}

    core::BaseConnectable * getConnectable() override { return m_socket->getConnectable(); }

    void externalDraw(NodeView * fw) {
        if (type()==OUTPUT) ed::BeginPin(m_ID, ed::PinKind::Output);
        else ed::BeginPin(m_ID, ed::PinKind::Input);
        drawIcon();
        ed::EndPin();

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
            fw->draw_tool_tip(this,[this](){ print_insight(); });
        }
    }

    void menuAction(NodeView * /*fw*/) {
        // if (!ImGui::BeginPopup("Node Menu"))
        //     return;

        if (ImGui::BeginPopup("Pin Menu")) {
            std::string user_input = m_pin->getName();
            // if (ImGui::InputText("##name", &user_input, ImGuiInputTextFlags_EnterReturnsTrue)) {
            //     m_pin->setName(user_input);
            // }
            ImGui::TextDisabled("(name= %s)", getName());
            ImGui::TextDisabled("(origin= %s)", m_socket->getName());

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

private:
    BaseSocket * m_socket;
    BaseExportedPin * m_pin;

};

class BaseMultiplexSocket : public BaseSocket {
public:
    BaseMultiplexSocket(BaseExportedPin * pin)
    : BaseSocket(pin)
    , m_pin(pin) {}

    void drawIcon() const override {
        // m_socket->drawIcon();

        ImVec2 size(PIN_ICON_SIZE, PIN_ICON_SIZE);

        if (ImGui::IsRectVisible(size))
        {
            ImVec2 cursorPos = ImGui::GetCursorScreenPos();
            ImDrawList* drawList = ImGui::GetWindowDrawList();

            ImRect rect(cursorPos, cursorPos + size);

            int alpha = VALID_ALPHA;
            ImColor color = type_to_color(m_pin->getAccessor()->getOwnerTypeInfo(), alpha);

            // === ICI tu choisis ton icône ===

            do_draw_icon(drawList,rect,color);
        }

        ImGui::Dummy(size);
    }



    // bool inline GroupNodeGui::canBeMultiplex(BaseSocket * s) {
    //     return dynamic_cast<SocketLink_In*>(s) ||
    //            dynamic_cast<SocketLink_Out*>(s) ||
    //            dynamic_cast<SocketSignal_In*>(s) ||
    //            dynamic_cast<SocketSignal_Out*>(s);
    // }

    // GroupNodeGui::MuxKind GroupNodeGui::getMuxKind(BaseSocket* s) {
    //     if (dynamic_cast<SocketLink_In*>(s))    return MuxKind::LINK_IN;
    //     if (dynamic_cast<SocketLink_Out*>(s))   return MuxKind::LINK_OUT;
    //     if (dynamic_cast<SocketSignal_In*>(s))  return MuxKind::SIGNAL_IN;
    //     if (dynamic_cast<SocketSignal_Out*>(s)) return MuxKind::SIGNAL_OUT;

    //     throw std::runtime_error("Socket not multiplexable");
    // }

    // GroupNodeGui::Multiplexer* GroupNodeGui::findMultiplexer(BaseSocket* s) {
    //     for (auto& mux : m_multiplexers) {
    //         if (mux.sockets.count(s))
    //             return &mux;
    //     }
    //     return nullptr;
    // }

    // std::vector<BaseSocket*> GroupNodeGui::getFreeMultiplexableSockets() {
    //     std::vector<BaseSocket*> result;

    //     auto test = [&](BaseSocket* s)
    //     {
    //         if (!canBeMultiplex(s))
    //             return;

    //         if (findMultiplexer(s))
    //             return;

    //         result.push_back(s);
    //     };

    //     for (auto& [s, name] : m_exported_inputs)
    //         test(s);

    //     for (auto& [s, name] : m_exported_outputs)
    //         test(s);

    //     return result;
    // }

    // std::map<GroupNodeGui::MuxKind, std::vector<BaseSocket*>> GroupNodeGui::groupFreeSockets() {
    //     std::map<MuxKind, std::vector<BaseSocket*>> grouped;

    //     for (auto* s : getFreeMultiplexableSockets())
    //     {
    //         grouped[getMuxKind(s)].push_back(s);
    //     }

    //     return grouped;
    // }

    // std::string GroupNodeGui::getExportedName(BaseSocket* s) const
    // {
    //     if (m_exported_inputs.count(s))
    //         return m_exported_inputs.at(s)->getName();
    //     if (m_exported_outputs.count(s))
    //         return m_exported_outputs.at(s)->getName();
    //     return s->getName(); // pas externalisé
    // }

    // std::vector<BaseSocket*> GroupNodeGui::getSocketsOfType(MuxKind kind) {
    //     std::vector<BaseSocket*> result;

    //     auto test = [&](BaseSocket* s)
    //     {
    //         if (!canBeMultiplex(s))
    //             return;

    //         if (getMuxKind(s) != kind)
    //             return;

    //         // Exclure les sockets déjà dans un multiplexeur
    //         if (findMultiplexer(s))
    //             return;

    //         result.push_back(s);
    //     };

    //     for (auto& [s, _] : m_exported_inputs)
    //         test(s);

    //     for (auto& [s, _] : m_exported_outputs)
    //         test(s);

    //     return result;
    // }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    unsigned getNbEvent() override { return 0; }

    void print_insight() override {
        ImGui::Text("%s (%s)",getName(),core::helper::NameDecoder::decodeFullName(m_pin->getTypeInfo()).c_str());
        for (core::BaseConnectable* c : m_pin->getAccessor()->getConnectable()) {
            ImGui::Text(" - %s",c->getConnectableOwner()->getConnectablePath(c->getName()).c_str());
        }
    }

    virtual void do_draw_icon(ImDrawList* drawList,const ImRect& rect,ImU32 color) const = 0;

    void update_links() override {
        // m_socket->update_links();
    }

    void menuAction(NodeView * ) override {
        // // =====================================================
        // // CREATE MULTIPLEXER (NEW DESIGN)
        // // =====================================================
        // auto groupedFree = groupFreeSockets(); // map<MuxKind, vector<BaseSocket*>>

        // if (!groupedFree.empty()) {
        //     if (ImGui::BeginMenu("Create Multiplexer")) {

        //         for (auto kind : { MuxKind::LINK_IN, MuxKind::LINK_OUT,MuxKind::SIGNAL_IN, MuxKind::SIGNAL_OUT }) {
        //             if (groupedFree.count(kind) == 0 || groupedFree[kind].empty())
        //                 continue;

        //             // Sous-menu pour ce type
        //             const char* menuName = nullptr;
        //             switch(kind) {
        //                 case MuxKind::LINK_IN:    menuName = "Link In"; break;
        //                 case MuxKind::LINK_OUT:   menuName = "Link Out"; break;
        //                 case MuxKind::SIGNAL_IN:  menuName = "Signal In"; break;
        //                 case MuxKind::SIGNAL_OUT: menuName = "Signal Out"; break;
        //             }

        //             if (ImGui::BeginMenu(menuName))
        //             {
        //                 // Nom par défaut auto-incrémenté
        //                 std::string newName = makeUniqueName("multiplexer");
        //                 std::string user_input = newName;
        //                 if (ImGui::InputText("Name", &user_input,
        //                         ImGuiInputTextFlags_EnterReturnsTrue))
        //                 {
        //                     if (!nameExists(user_input))
        //                         newName = user_input;
        //                 }

        //                 ImGui::Separator();
        //                 ImGui::Text("Available Pins");

        //                 // --- Affiche les sockets libres de ce type ---
        //                 for (auto* s : groupedFree[kind])
        //                 {
        //                     ImGui::PushID(s);

        //                     std::string displayName = getExportedName(s);

        //                     bool checked = m_selection_multiplexer.count(s);
        //                     if (ImGui::Checkbox(displayName.c_str(), &checked))
        //                     {
        //                         if (checked)
        //                             m_selection_multiplexer.insert(s);
        //                         else
        //                             m_selection_multiplexer.erase(s);
        //                     }

        //                     ImGui::PopID();
        //                 }

        //                 ImGui::Separator();

        //                 bool valid = !newName.empty() && !nameExists(newName) &&
        //                              !m_selection_multiplexer.empty();
        //                 ImGui::BeginDisabled(!valid);

        //                 if (ImGui::Button("Create"))
        //                 {
        //                     m_multiplexers.emplace_back();
        //                     auto& mux = m_multiplexers.back();

        //                     mux.id = m_next_mux_id++;
        //                     mux.kind = kind;                     // <-- affecte le type
        //                     mux.name = newName;
        //                     mux.sockets = m_selection_multiplexer;

        //                     // reset pour le prochain multiplexeur
        //                     m_selection_multiplexer.clear();
        //                 }

        //                 ImGui::EndDisabled();
        //                 ImGui::EndMenu();
        //             }
        //         }

        //         ImGui::EndMenu();
        //     }
        // }

        // // =====================================================
        // // EXISTING MULTIPLEXERS
        // // =====================================================
        // for (auto& mux : m_multiplexers)
        // {
        //     ImGui::PushID(mux.id);

        //     if (ImGui::BeginMenu(mux.name.c_str()))
        //     {
        //         ImGui::InputText("Name", &mux.name,ImGuiInputTextFlags_EnterReturnsTrue);

        //         ImGui::Separator();
        //         ImGui::Text("Sockets in Multiplexer");

        //         // --- Sockets déjà dans le mux (checkbox cochée) ---
        //         for (auto* s : mux.sockets)
        //         {
        //             ImGui::PushID(s);

        //             std::string displayName = getExportedName(s);
        //             bool checked = true;
        //             if (ImGui::Checkbox(displayName.c_str(), &checked))
        //             {
        //                 if (!checked)
        //                     mux.sockets.erase(s); // supprime du multiplexeur
        //             }

        //             ImGui::PopID();
        //         }

        //         ImGui::Separator();
        //         ImGui::Text("Available Sockets (same type)");

        //         // --- Sockets disponibles du même type, non inclus ---
        //         for (auto* s : getSocketsOfType(mux.kind))
        //         {
        //             if (mux.sockets.count(s))
        //                 continue;

        //             ImGui::PushID(s);

        //             std::string displayName = getExportedName(s);
        //             bool checked = false;
        //             if (ImGui::Checkbox(displayName.c_str(), &checked))
        //             {
        //                 if (checked)
        //                     mux.sockets.insert(s); // ajoute au multiplexeur
        //             }

        //             ImGui::PopID();
        //         }

        //         ImGui::EndMenu();
        //     }

        //     ImGui::PopID();
        // }

        // // remove empty mux
        // m_multiplexers.erase(
        //     std::remove_if(m_multiplexers.begin(), m_multiplexers.end(),
        //                    [](const Multiplexer& m){ return m.sockets.empty(); }),
        //     m_multiplexers.end()
        // );
    }

    core::BaseConnectable * getConnectable() override { return NULL; }

    void externalDraw(NodeView * fw) {
        if (type()==OUTPUT) ed::BeginPin(m_ID, ed::PinKind::Output);
        else ed::BeginPin(m_ID, ed::PinKind::Input);
        drawIcon();
        ed::EndPin();

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
            fw->draw_tool_tip(this,[this](){ print_insight(); });
        }
    }

private:
    BaseExportedPin * m_pin;

protected:
    static void DrawMuxLinkIcon(ImDrawList* drawList,const ImRect& rect,ImU32 color,SocketType type,int pinCount = 3) {
        bool leftToRight = (type == INPUT) ? false : true;

        pinCount = ImClamp(pinCount, 2, 3);

        const float w = rect.GetWidth();
        const float scale = w / 24.0f;
        const float thickness = 2.0f * scale;

        ImRect canvas(
            rect.Min.x + 3.0f * scale,
            rect.Min.y + 3.0f * scale,
            rect.Max.x - 3.0f * scale,
            rect.Max.y - 3.0f * scale);

        const float left  = canvas.Min.x;
        const float right = canvas.Max.x;
        const float centerY = canvas.GetCenter().y;

        // jonction proche du côté input
        const float junctionX =
            leftToRight
                ? canvas.Min.x + canvas.GetWidth() * 0.40f
                : canvas.Min.x + canvas.GetWidth() * 0.60f;

        float spacing = canvas.GetHeight() / (pinCount + 1);

        float y[3];
        for (int i = 0; i < pinCount; ++i)
            y[i] = canvas.Min.y + spacing * (i + 1);

        ImVec2 junction(junctionX, centerY);

        // === CÔTÉ INPUT ===
        float inputX  = leftToRight ? left : right;
        float outputX = leftToRight ? right : left;

        // branches vers jonction
        for (int i = 0; i < pinCount; ++i)
        {
            drawList->AddLine(
                ImVec2(inputX, y[i]),
                junction,
                color,
                thickness);
        }

        // ligne principale vers sortie
        float lineEndX = leftToRight
            ? outputX - 4.0f * scale
            : outputX + 4.0f * scale;

        drawList->AddLine(
            junction,
            ImVec2(lineEndX, centerY),
            color,
            thickness);

        // === mini roue côté sortie ===
        float r = 3.0f * scale;

        ImVec2 wheelCenter = leftToRight
            ? ImVec2(outputX - r - 1.0f * scale, centerY+1)
            : ImVec2(outputX + r + 1.0f * scale, centerY+0.5);

        drawList->AddCircleFilled(wheelCenter, r, color, 16);
    }

    static void DrawMuxSignalIcon(ImDrawList* drawList,const ImRect& rect,ImU32 color,SocketType type,int pinCount = 3) {
        bool leftToRight = (type == INPUT) ? true : false;

        pinCount = ImClamp(pinCount, 2, 3);

        const float w = rect.GetWidth();
        const float scale = w / 24.0f;
        const float thickness = 2.0f * scale;

        ImRect canvas(
            rect.Min.x + 3.0f * scale,
            rect.Min.y + 3.0f * scale,
            rect.Max.x - 3.0f * scale,
            rect.Max.y - 3.0f * scale);

        const float left  = canvas.Min.x;
        const float right = canvas.Max.x;
        const float centerY = canvas.GetCenter().y;

        const float junctionX =
            leftToRight
                ? canvas.Min.x + canvas.GetWidth() * 0.40f
                : canvas.Min.x + canvas.GetWidth() * 0.60f;

        float spacing = canvas.GetHeight() / (pinCount + 1);

        float y[3];
        for (int i = 0; i < pinCount; ++i)
            y[i] = canvas.Min.y + spacing * (i + 1);

        ImVec2 junction(junctionX, centerY);

        float inputX  = leftToRight ? left : right;
        float outputX = leftToRight ? right : left;

        // branches vers jonction
        for (int i = 0; i < pinCount; ++i)
        {
            drawList->AddLine(
                ImVec2(inputX, y[i]),
                junction,
                color,
                thickness);
        }

        // ligne principale
        float lineEndX = leftToRight
            ? outputX - 5.0f * scale
            : outputX + 5.0f * scale;

        drawList->AddLine(
            junction,
            ImVec2(lineEndX, centerY),
            color,
            thickness);

        // === flèche côté sortie ===
        float arrow = 6.0f * scale;

        if (leftToRight)
        {
            drawList->AddTriangleFilled(
                ImVec2(outputX, centerY),
                ImVec2(outputX - arrow, centerY - arrow * 0.6f + 0.5),
                ImVec2(outputX - arrow, centerY + arrow * 0.6f + 0.5),
                color);
        }
        else
        {
            drawList->AddTriangleFilled(
                ImVec2(outputX, centerY),
                ImVec2(outputX + arrow, centerY - arrow * 0.6f + 0.5),
                ImVec2(outputX + arrow, centerY + arrow * 0.6f + 0.5),
                color);
        }
    }


};

class MultiplexLinkInSocket : public BaseMultiplexSocket {
public:

    MultiplexLinkInSocket(core::BaseMultiplexorLinkInputAccessor * acc, BaseExportedPin * pin)
    : BaseMultiplexSocket(pin)
    , m_multiplex(acc)
    {}

    SocketType type() const override { return INPUT; }

    bool canConnect(BaseSocket * p) override {
        auto d = dynamic_cast<SocketData_Out*>(p);
        if (! d) return false;
        return m_multiplex->canConnect(d->getOwner());
    }

    void connect(BaseSocket * p) override {
        auto d = dynamic_cast<SocketData_Out*>(p);
        if (! d) return;
        m_multiplex->connect(d->getOwner());
    }

    void disconnect(BaseSocket * p) override {
        auto d = dynamic_cast<SocketData_Out*>(p);
        if (! d) return;
        m_multiplex->disconnect(d->getOwner());
    }

    void do_draw_icon(ImDrawList* drawList,const ImRect& rect,ImU32 color) const override {
        DrawMuxLinkIcon(drawList,rect,color,INPUT);
    }

private:
    core::BaseMultiplexorLinkInputAccessor * m_multiplex;
};

class MultiplexLinkOutSocket : public BaseMultiplexSocket {
public:

    MultiplexLinkOutSocket(core::BaseMultiplexorLinkOutputAccessor * m, BaseExportedPin * pin)
    : BaseMultiplexSocket(pin)
    , m_multiplex(m) {}

    SocketType type() const override { return OUTPUT; }

    bool canConnect(BaseSocket * p) override {
        if (auto d = dynamic_cast<SocketData_In*>(p)) {
            return m_multiplex->canConnect(d->getOwner());
        }
        return false;
    }

    void connect(BaseSocket * p) override {
        if (auto d = dynamic_cast<SocketData_In*>(p)) {
            m_multiplex->connect(d->getOwner());
        }
    }

    void disconnect(BaseSocket * p) override {
        if (auto d = dynamic_cast<SocketData_In*>(p)) {
            m_multiplex->disconnect(d->getOwner());
        }
    }

    void do_draw_icon(ImDrawList* drawList,const ImRect& rect,ImU32 color) const override {
        DrawMuxLinkIcon(drawList,rect,color,OUTPUT);
    }

private:
    core::BaseMultiplexorLinkOutputAccessor * m_multiplex;
};

class MultiplexSignalInSocket : public BaseMultiplexSocket {
public:

    MultiplexSignalInSocket(core::BaseMultiplexorSignalInputAccessor * m, BaseExportedPin * pin)
    : BaseMultiplexSocket(pin)
    , m_multiplex(m) {}

    SocketType type() const override { return INPUT; }

    bool canConnect(BaseSocket * p) override {
        if (auto d = dynamic_cast<SocketSignal_Out*>(p)) {
            return m_multiplex->canConnect(d->getOwner()->getSignal());
        } else if (auto d = dynamic_cast<SocketData_Out*>(p)) {
            return m_multiplex->canConnect(&d->getOwner()->signal_modification) ||
                   m_multiplex->canConnect(&d->getOwner()->signal_validation) ||
                   m_multiplex->canConnect(&d->getOwner()->signal_invalidation);
        }
        return false;
    }

    void connect(BaseSocket * p) override {
        if (auto d = dynamic_cast<SocketSignal_Out*>(p)) {
            m_multiplex->connect(d->getOwner()->getSignal());
        } else if (auto d = dynamic_cast<SocketData_Out*>(p)) {
            m_multiplex->connect(&d->getOwner()->signal_modification);
            m_multiplex->connect(&d->getOwner()->signal_validation);
            m_multiplex->connect(&d->getOwner()->signal_invalidation);
        }
    }

    void disconnect(BaseSocket * p) override {
        if (auto d = dynamic_cast<SocketSignal_Out*>(p)) {
            m_multiplex->disconnect(d->getOwner()->getSignal());
        } else if (auto d = dynamic_cast<SocketData_Out*>(p)) {
            m_multiplex->disconnect(&d->getOwner()->signal_modification);
            m_multiplex->disconnect(&d->getOwner()->signal_validation);
            m_multiplex->disconnect(&d->getOwner()->signal_invalidation);
        }
    }

    void do_draw_icon(ImDrawList* drawList,const ImRect& rect,ImU32 color) const override {
        DrawMuxSignalIcon(drawList,rect,color,INPUT);
    }

private:
    core::BaseMultiplexorSignalInputAccessor * m_multiplex;
};

class MultiplexSignalOutSocket : public BaseMultiplexSocket {
public:

    MultiplexSignalOutSocket(core::BaseMultiplexorSignalOutputAccessor * m, BaseExportedPin * pin)
    : BaseMultiplexSocket(pin)
    , m_multiplex(m) {}

    SocketType type() const override { return OUTPUT; }

    bool canConnect(BaseSocket * p) override {
        if (auto d = dynamic_cast<SocketSignal_In*>(p)) {
            return m_multiplex->canConnect(d->getOwner());
        }
        return false;
    }

    void connect(BaseSocket * p) override {
        if (auto d = dynamic_cast<SocketSignal_In*>(p)) {
            m_multiplex->connect(d->getOwner());
        }
    }

    void disconnect(BaseSocket * p) override {
        if (auto d = dynamic_cast<SocketSignal_In*>(p)) {
            m_multiplex->disconnect(d->getOwner());
        }
    }

    void do_draw_icon(ImDrawList* drawList,const ImRect& rect,ImU32 color) const override {
        DrawMuxSignalIcon(drawList,rect,color,OUTPUT);
    }

private:
    core::BaseMultiplexorSignalOutputAccessor * m_multiplex;
};



//NODE
class GroupExportedNode : public NodeActionGui {
public:

    GroupExportedNode()
    : m_id(this)
    {}

    typedef std::shared_ptr<NodeActionGui> SPtr;

    void dragAction(NodeView * ) {}

    void resizeAction(NodeView * /*fw*/) {}

    void doubleClickAction(NodeView * /*fw*/) {}

    void drawTreeMenu(NodeView * ) {}

    void menuAction(NodeView * /*fw*/) {}

    ed::NodeId getId() const { return m_id;}

    void draw_expanded(NodeView * fw, BaseExportedPin * pin, float x,float y) {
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

class ExportedPinInput : public BaseExportedPin {
public:

    ExportedPinInput(core::BlockInput * s)
    : m_owner(s)
    , m_socket(NULL) {
        auto pin = NodeEditor::toPinGui(s->getInput());
        std::vector<BaseSocket*> sockets;
        pin->gather_sockets(sockets);

        for (auto s : sockets) {
            if (! s->type()) {
                m_socket = std::shared_ptr<ExportedSocket>(new ExportedSocket(s,this));
            }
        }
    }

    core::BaseBlockAccessor * getAccessor() const override { return m_owner; }

    void draw_expanded(NodeView * fw, float x,float y) override {
        m_node.draw_expanded(fw,this,x,y);
    }

protected:
    core::BlockInput * m_owner;
    std::shared_ptr<ExportedSocket> m_socket;
    GroupExportedNode m_node;

    float do_draw(NodeView * fw,unsigned ) {
        if (m_socket) {
            m_socket->externalDraw(fw);
        }
        return 0.0;
    }
};

class ExportedPinOutput : public BaseExportedPin {
public:

    ExportedPinOutput(core::BlockOutput * s)
    : m_owner(s)
    , m_socket(NULL) {
        auto pin = NodeEditor::toPinGui(s->getOutput());
        std::vector<BaseSocket*> sockets;
        pin->gather_sockets(sockets);

        for (auto s : sockets) {
            if (s->type()) {
                m_socket = std::shared_ptr<ExportedSocket>(new ExportedSocket(s,this));
            }
        }
    }

    core::BaseBlockAccessor * getAccessor() const override { return m_owner; }

    void draw_expanded(NodeView * fw, float x,float y) override {
        m_node.draw_expanded(fw,this,x,y);
    }

protected:
    core::BlockOutput * m_owner;
    std::shared_ptr<ExportedSocket> m_socket;
    GroupExportedNode m_node;

    float do_draw(NodeView * fw,unsigned x) {
        if (m_socket) {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + x);
            m_socket->externalDraw(fw);
        }
        return 0.0;
    }
};

class TMultiplexPinLinkInput : public BaseExportedPin {
public:

    TMultiplexPinLinkInput(core::BaseMultiplexorLinkInputAccessor * in)
    : m_owner(in)
    , m_socket(in,this){}

    core::BaseBlockAccessor * getAccessor() const override { return m_owner; }

    void draw_expanded(NodeView * fw, float x,float y) override {
        m_node.draw_expanded(fw,this,x,y);
    }

protected:
    core::BaseMultiplexorLinkInputAccessor * m_owner;
    MultiplexLinkInSocket m_socket;
    GroupExportedNode m_node;

    float do_draw(NodeView * fw,unsigned ) {
        m_socket.externalDraw(fw);
        return 0.0;
    }
};

class TMultiplexPinSignalInput : public BaseExportedPin {
public:

    TMultiplexPinSignalInput(core::BaseMultiplexorSignalInputAccessor * in)
    : m_owner(in)
    , m_socket(in,this){}

    core::BaseBlockAccessor * getAccessor() const override { return m_owner; }

    void draw_expanded(NodeView * fw, float x,float y) override {
        m_node.draw_expanded(fw,this,x,y);
    }

protected:
    core::BaseMultiplexorSignalInputAccessor * m_owner;
    MultiplexSignalInSocket m_socket;
    GroupExportedNode m_node;

    float do_draw(NodeView * fw,unsigned ) {
        m_socket.externalDraw(fw);
        return 0.0;
    }
};

// template<class T>
class TMultiplexPinLinkOutput : public BaseExportedPin {
public:

    TMultiplexPinLinkOutput(core::BaseMultiplexorLinkOutputAccessor * out)
    : m_owner(out)
    , m_socket(out,this){}

    core::BaseBlockAccessor * getAccessor() const override { return m_owner; }

    void draw_expanded(NodeView * fw, float x,float y) override {
        m_node.draw_expanded(fw,this,x,y);
    }

protected:
    core::BaseMultiplexorLinkOutputAccessor * m_owner;
    MultiplexLinkOutSocket m_socket;
    GroupExportedNode m_node;

    float do_draw(NodeView * fw,unsigned x) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + x);
        m_socket.externalDraw(fw);
        return 0.0;
    }
};

// template<class T>
class TMultiplexPinSignalOutput : public BaseExportedPin {
public:

    TMultiplexPinSignalOutput(core::BaseMultiplexorSignalOutputAccessor * out)
    : m_owner(out)
    , m_socket(out,this){}

    core::BaseBlockAccessor * getAccessor() const override { return m_owner; }

    void draw_expanded(NodeView * fw, float x,float y) override {
        m_node.draw_expanded(fw,this,x,y);
    }

protected:
    core::BaseMultiplexorSignalOutputAccessor * m_owner;
    MultiplexSignalOutSocket m_socket;
    GroupExportedNode m_node;

    float do_draw(NodeView * fw,unsigned x) {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + x);
        m_socket.externalDraw(fw);
        return 0.0;
    }
};


}

