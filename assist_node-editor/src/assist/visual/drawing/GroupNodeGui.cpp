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

    virtual void setName(const std::string & n) = 0;

};

class GroupExportedSocket : public BaseSocket {
public:

    GroupExportedSocket(BaseSocket * s,BaseExportedPin * pin)
    : BaseSocket(pin)
    , m_socket(s)
    , m_pin(pin)
    {}

    void drawIcon() const override { m_socket->drawIcon(); }

    const std::type_info& getTypeInfo() const override { return m_socket->getTypeInfo(); }

    SocketType type() const override { return m_socket->type(); }

    unsigned getNbEvent() override { return m_socket->getNbEvent(); }

    void print_insight() override { m_socket->print_insight();}

    bool canConnect(BaseSocket * p) override { return m_socket->canConnect(p); }

    void connect(BaseSocket * p) override { m_socket->connect(p); }

    void disconnect(BaseSocket * p) override { m_socket->disconnect(p); }

    void update_links() override {}

    core::BaseConnectable * getConnectable() override { return m_socket->getConnectable(); }

    float externalDraw(NodeView * fw) {
        if (type()==OUTPUT) ed::BeginPin(m_ID, ed::PinKind::Output);
        else ed::BeginPin(m_ID, ed::PinKind::Input);
        drawIcon();
        ed::EndPin();

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
            fw->draw_tool_tip(this,[this](){ print_insight(); });
        }

        return 0.0;
    }

    void menuAction(NodeView * /*fw*/) {
        // if (!ImGui::BeginPopup("Node Menu"))
        //     return;

        if (ImGui::BeginPopup("Pin Menu")) {
            std::string user_input = m_pin->getName();
            if (ImGui::InputText("##name", &user_input, ImGuiInputTextFlags_EnterReturnsTrue)) {
                m_pin->setName(user_input);
            }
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

class BaseGroupMultiplexSocket : public BaseSocket {
public:
    BaseGroupMultiplexSocket(BaseExportedPin * pin)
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
            ImColor color = type_to_color(typeid(*this), alpha);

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

    void print_insight() override {}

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

    float externalDraw(NodeView * fw) {
        if (type()==OUTPUT) ed::BeginPin(m_ID, ed::PinKind::Output);
        else ed::BeginPin(m_ID, ed::PinKind::Input);
        drawIcon();
        ed::EndPin();

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
            fw->draw_tool_tip(this,[this](){ print_insight(); });
        }

        return 0.0;
    }

private:
    BaseExportedPin * m_pin;

protected:
    static void DrawMuxLinkIcon(ImDrawList* drawList,const ImRect& rect,ImU32 color,SocketType type,int pinCount = 3) {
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

class GroupMultiplexLinkInSocket : public BaseGroupMultiplexSocket {
public:

    GroupMultiplexLinkInSocket(BaseExportedPin * pin)
    : BaseGroupMultiplexSocket(pin)
    {}

    SocketType type() const override { return INPUT; }

    bool canConnect(BaseSocket * p) override {
        return false;
    }

    void connect(BaseSocket * p) override {
        // m_socket->connect(p);
    }

    void disconnect(BaseSocket * p) override {
        // m_socket->disconnect(p);
    }

    void do_draw_icon(ImDrawList* drawList,const ImRect& rect,ImU32 color) const override {
        DrawMuxLinkIcon(drawList,rect,color,INPUT);
    }


private:

};

class GroupMultiplexLinkOutSocket : public BaseGroupMultiplexSocket {
public:

    GroupMultiplexLinkOutSocket(BaseExportedPin * pin)
    : BaseGroupMultiplexSocket(pin)
    {}

    SocketType type() const override { return OUTPUT; }

    bool canConnect(BaseSocket * p) override {
        return false;
    }

    void connect(BaseSocket * p) override {
        // m_socket->connect(p);
    }

    void disconnect(BaseSocket * p) override {
        // m_socket->disconnect(p);
    }

    void do_draw_icon(ImDrawList* drawList,const ImRect& rect,ImU32 color) const override {
        DrawMuxLinkIcon(drawList,rect,color,OUTPUT);
    }

private:

};

class GroupMultiplexSignalInSocket : public BaseGroupMultiplexSocket {
public:

    GroupMultiplexSignalInSocket(BaseExportedPin * pin)
    : BaseGroupMultiplexSocket(pin)
    {}

    SocketType type() const override { return INPUT; }

    bool canConnect(BaseSocket * p) override {
        return false;
    }

    void connect(BaseSocket * p) override {
        // m_socket->connect(p);
    }

    void disconnect(BaseSocket * p) override {
        // m_socket->disconnect(p);
    }

    void do_draw_icon(ImDrawList* drawList,const ImRect& rect,ImU32 color) const override {
        DrawMuxSignalIcon(drawList,rect,color,INPUT);
    }

private:


};

class GroupMultiplexSignalOutSocket : public BaseGroupMultiplexSocket {
public:

    GroupMultiplexSignalOutSocket(BaseExportedPin * pin)
    : BaseGroupMultiplexSocket(pin)
    {}

    SocketType type() const override { return OUTPUT; }

    bool canConnect(BaseSocket * p) override {
        return false;
    }

    void connect(BaseSocket * p) override {
        // m_socket->connect(p);
    }

    void disconnect(BaseSocket * p) override {
        // m_socket->disconnect(p);
    }

    void do_draw_icon(ImDrawList* drawList,const ImRect& rect,ImU32 color) const override {
        DrawMuxSignalIcon(drawList,rect,color,OUTPUT);
    }

private:


};

class GroupExportedPin : public BaseExportedPin {
public:

    GroupExportedPin(BaseSocket * s, GroupNodeGui * group)
    : m_socket(s,this)
    , m_group(group)
    {
        m_exported_name = group->makeUniqueName(s->getName());
    }

    void gather_sockets(std::vector<BaseSocket*> & sockets) {}

    void get_links(std::vector<LinkGui*> & links) {}

    bool isVisible() const { return true; }

    void setVisible(bool ) override {}

    const char * getName() const override { return m_exported_name.c_str(); }

    void setName(const std::string & s) {
        if (! m_group->nameExists(s)) {
            m_exported_name = s;
        }
        m_exported_name = s;
    }

protected:
    GroupExportedSocket m_socket;
    GroupNodeGui * m_group;
    std::string m_exported_name;

    float do_draw(NodeView * fw,unsigned ) {
        return m_socket.externalDraw(fw);
    }
};

template<class T>
class TGroupMultiplexPin : public BaseExportedPin {
public:

    TGroupMultiplexPin(GroupNodeGui * group)
    : m_group(group) {
        m_socket = std::shared_ptr<BaseGroupMultiplexSocket>(new T(this));
        m_exported_name = group->makeUniqueName("Multiplexor");
    }

    void gather_sockets(std::vector<BaseSocket*> & sockets) {}

    void get_links(std::vector<LinkGui*> & links) {}

    bool isVisible() const { return true; }

    void setVisible(bool ) override {}

    const char * getName() const override { return m_exported_name.c_str(); }

    void setName(const std::string & s) { m_exported_name = s; }

protected:
    std::shared_ptr<BaseGroupMultiplexSocket> m_socket;
    std::string m_exported_name;
    GroupNodeGui * m_group;

    float do_draw(NodeView * fw,unsigned ) {
        return m_socket->externalDraw(fw);
    }
};

class GroupExportedNode : public NodeActionGui {
public:

    GroupExportedNode(std::shared_ptr<BaseExportedPin> pin)
    : m_pin(pin)
    , m_id(this)
    {}

    typedef std::shared_ptr<NodeActionGui> SPtr;

    void dragAction(NodeView * ) {}

    void resizeAction(NodeView * /*fw*/) {}

    void doubleClickAction(NodeView * /*fw*/) {}

    void drawTreeMenu(NodeView * ) {}

    void menuAction(NodeView * /*fw*/) {}

    ed::NodeId getId() const { return m_id;}

    const char * getName() const { return m_pin->getName(); }

    void setName(const std::string & n) { m_pin->setName(n); }

    void draw(NodeView * fw, float x,float y) {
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
        m_pin->draw(fw,y);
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
    std::shared_ptr<BaseExportedPin> m_pin;
    ed::NodeId m_id;
};

GroupNodeGui::GroupNodeGui()
: p_name(_init(std::string("group"),"name",""))
, m_group_id((size_t) this)
, m_ID(this)
{}

GroupNodeGui::~GroupNodeGui() {
    auto model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;
        gui->setGroup(0);
    }
}

void GroupNodeGui::drawTreeMenu(NodeView * ) {
    if (ImGui::TreeNodeEx(getName(),ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TreePop();
    }
}

void GroupNodeGui::deleteNode() {
    NodeEditor::getContext()->deleteGroup(this);
}

// ------------------------------------------------------------
// Check if a name already exists among exported pins + mux
// ------------------------------------------------------------
bool GroupNodeGui::nameExists(const std::string& name) const
{
    for (auto& [_, n] : m_exported_inputs)
        if (n->getName() == name) return true;

    for (auto& [_, n] : m_exported_outputs)
        if (n->getName() == name) return true;

    for (auto& m : m_multiplexors)
        if (m->getName() == name) return true;

    return false;
}

// ------------------------------------------------------------
// Generate unique name automatically
// ------------------------------------------------------------
std::string GroupNodeGui::makeUniqueName(const std::string& base) const
{
    if (!nameExists(base))
        return base;

    int i = 1;
    while (true)
    {
        std::string candidate = base + "_" + std::to_string(i);
        if (!nameExists(candidate))
            return candidate;
        ++i;
    }
}

void GroupNodeGui::menuAction(NodeView* /*fw*/)
{
    if (!ImGui::BeginPopup("Node Menu"))
        return;

    // =====================================================
    // EXPORT PINS
    // =====================================================
    if (ImGui::BeginMenu("Export Pins"))
    {
        const float arrowWidth  = ImGui::GetFrameHeight();

        for (auto* child : getChilds())
        {
            if (!ImGui::BeginMenu(child->getName())) continue;

            std::vector<BaseSocket*> sockets;
            child->gather_sockets(sockets);

            float maxNameWidth = 0.0f;
            for (auto s : sockets) {
                float w = ImGui::CalcTextSize(s->getName()).x + 10;
                if (w > maxNameWidth) maxNameWidth = w;
            }

            std::map<NodePinGui*,std::pair<BaseSocket*,BaseSocket*>> pins;
            for (auto s : sockets) {
                if (! s->type()) pins[s->get_pin()].first = s;
                else pins[s->get_pin()].second = s;
            }


            for (auto & [pin, pair] : pins) {
                ImGui::PushID(pin);

                if (pair.first) {
                    auto s = pair.first;
                    bool exported = m_exported_inputs.count(s);

                    ImGuiDir dir = exported ? ImGuiDir_Left : ImGuiDir_None;
                    if (ImGui::ArrowButton("##in", dir)) {
                        if (exported) m_exported_inputs.erase(s);
                        else {
                            std::shared_ptr<GroupExportedPin> pin(new GroupExportedPin(s,this));
                            m_exported_inputs[s] = pin;
                            m_node_ordered_input.push_back(std::shared_ptr<GroupExportedNode>(new GroupExportedNode(pin)));
                        }
                    }
                } else {
                    ImGui::Dummy(ImVec2(arrowWidth, arrowWidth));
                }


                ImGui::SameLine();
                ImGui::PushItemWidth(maxNameWidth);

                    ImGui::BeginDisabled();
                    std::string originalName = pin->getName();
                    ImGui::InputText("##readonly", &originalName,ImGuiInputTextFlags_ReadOnly);
                    ImGui::EndDisabled();

                ImGui::PopItemWidth();
                ImGui::SameLine();

                if (pair.second) {
                    auto s = pair.second;
                    ImGui::PushID(s);
                    bool exported = m_exported_outputs.count(s);

                    ImGuiDir dir = exported ? ImGuiDir_Right : ImGuiDir_None;
                    if (ImGui::ArrowButton("##out", dir)) {
                        if (exported) m_exported_outputs.erase(s);
                        else {
                            std::shared_ptr<GroupExportedPin> pin(new GroupExportedPin(s,this));
                            m_exported_outputs[s] = pin;
                            m_node_ordered_output.push_back(std::shared_ptr<GroupExportedNode>(new GroupExportedNode(pin)));
                        }
                    }
                    ImGui::PopID();
                } else {
                    ImGui::Dummy(ImVec2(arrowWidth, arrowWidth));
                }

                ImGui::PopID();
            }

            ImGui::EndMenu();
        }

        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Create Multiplexer")) {
        if (ImGui::MenuItem("Multiplexor Link Input")) {
            std::shared_ptr<BaseExportedPin> pin(new TGroupMultiplexPin<GroupMultiplexLinkInSocket>(this));
            m_node_ordered_input.push_back(std::shared_ptr<GroupExportedNode>(new GroupExportedNode(pin)));
        }
        if (ImGui::MenuItem("Multiplexor Link Output")) {
            std::shared_ptr<BaseExportedPin> pin(new TGroupMultiplexPin<GroupMultiplexLinkOutSocket>(this));
            m_node_ordered_output.push_back(std::shared_ptr<GroupExportedNode>(new GroupExportedNode(pin)));
        }
        if (ImGui::MenuItem("Multiplexor Signal Input")) {
            std::shared_ptr<BaseExportedPin> pin(new TGroupMultiplexPin<GroupMultiplexSignalInSocket>(this));
            m_node_ordered_input.push_back(std::shared_ptr<GroupExportedNode>(new GroupExportedNode(pin)));
        }
        if (ImGui::MenuItem("Multiplexor Signal Output")) {
            std::shared_ptr<BaseExportedPin> pin(new TGroupMultiplexPin<GroupMultiplexSignalOutSocket>(this));
            m_node_ordered_output.push_back(std::shared_ptr<GroupExportedNode>(new GroupExportedNode(pin)));
        }

        ImGui::EndMenu();
    }


    ImGui::EndPopup();
}

// void GroupNodeGui::exposePin(BaseSocket* s) {
//     s->setExternalized(true); // marque que ce pin est exposé
//     m_exposed_sockets.insert(s); // m_exposed_sockets = std::set<BaseSocket*>
//     fit_size_to_childs(nullptr); // recalculer la taille pour afficher le pin
// }

// void GroupNodeGui::createMultiplexer(const std::vector<BaseSocket*>& sockets) {
//     MultiplexerSocket* mux = new MultiplexerSocket(sockets);
//     m_exposed_sockets.insert(mux);
//     fit_size_to_childs(nullptr);
// }

void GroupNodeGui::doubleClickAction(NodeView * /*fw*/) {
    is_expanded.setValue(! isExpanded());
}

void GroupNodeGui::fit_size_to_childs(NodeView * fw) {
    ContextParam & node_param = m_params[fw->getContextId()];
    Vec2d g_pos = node_param.position;
    Vec2d max_pos = node_param.position;

    // node_param.size = m_header_size;

    float border_left = /*ed::GetNodeSize(m_input.getId()).x + */size_padding_x();
    float border_right = /*ed::GetNodeSize(m_output.getId()).x + */size_padding_x();

    auto model_grouped_nodes = getChilds();
    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;

        auto pos = gui->getPosition(fw->getContextId());
        auto sz = gui->getSize(fw->getContextId());

        if (g_pos[0]>pos[0]-border_left) g_pos[0] = pos[0]-border_left;
        if (g_pos[1]>pos[1]-m_header_size[1]-15) g_pos[1] = pos[1] - m_header_size[1] -15;
        if (max_pos[0] < pos[0]+sz[0]+border_right) max_pos[0] = pos[0]+sz[0]+border_right;
        if (max_pos[1] < pos[1]+sz[1]+15) max_pos[1] = pos[1]+sz[1]+15;
    }

    node_param.position = g_pos;
    if (isExpanded()) node_param.size = max_pos - g_pos;
    // node_param.size[0] += 40;

    if (node_param.size[0] < m_header_size[0]) node_param.size[0] = m_header_size[0];
    if (node_param.size[1] < m_header_size[1]) node_param.size[1] = m_header_size[1];
}

void GroupNodeGui::translate(const std::string & cid,const Vec2d & t) {
    auto & params = m_params[cid];
    params.position += t;

    auto model_grouped_nodes = getChilds();
    for (auto it=model_grouped_nodes.cbegin();it!=model_grouped_nodes.cend();it++) {
        auto gui = *it;
        gui->translate(cid,t);
    }

}

Vec4f GroupNodeGui::getColor(NodeView * fw) {
    if (!getTag().empty()) {
        auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
        auto it = node_editor->getTagColors().find(getTag());
        if (it!=node_editor->getTagColors().cend()) return it->second;
    }

    return fw->get_group_color();
}

void GroupNodeGui::draw_external_pins(NodeView * fw) {
    std::vector<BaseSocket*> sockets;
    for (auto child : getChilds())
        child->gather_sockets(sockets);

    std::unordered_set<BaseSocket*> socket_set(sockets.begin(), sockets.end());

    std::unordered_set<BaseSocket*> external_socket_in;
    std::unordered_set<BaseSocket*> external_socket_out;

    for (auto* link : visual::NodeEditor::getContext()->getLinks()) {
        auto* in_socket  = link->getInputSocket();
        auto* out_socket = link->getOutputSocket();

        bool in_is_internal  = socket_set.count(in_socket);
        bool out_is_internal = socket_set.count(out_socket);

        if (in_is_internal ^ out_is_internal) {
            // une seule socket est interne → connexion externe
            visual::BaseSocket* internal_socket = in_is_internal ? in_socket : out_socket;

            if (! internal_socket->type()) external_socket_in.insert(internal_socket);
            else external_socket_out.insert(internal_socket);
        }
    }

    double sz_in = 0;
    for (auto s : external_socket_in) {
        double name_size = ImGui::CalcTextSize(s->getName()).x;
        sz_in = std::max(sz_in,name_size + 40);
    }

    double sz_out = 0;
    for (auto s : external_socket_out) {
        double name_size = ImGui::CalcTextSize(s->getName()).x;
        sz_out = std::max(sz_out,name_size + 40);
    }

    if (external_socket_in.size() || external_socket_out.size()) {
        ImGui::Spacing();
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(sz_in+sz_out, 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);
    }

    auto p = ImGui::GetCursorPos();
    for (auto s : external_socket_in) {
        s->draw(fw);
        ImGui::SameLine();
        ImGui::Text("%s",s->getName());
    }
    ImGui::SetCursorPosY(p.y);

    for (auto s : external_socket_out) {
        double name_size = ImGui::CalcTextSize(s->getName()).x;
        ImGui::SetCursorPosX(p.x + sz_in + sz_out - 40 - name_size);
        ImGui::Text("%s",s->getName());
        ImGui::SameLine();
        s->draw(fw);
    }

    ImGui::Dummy(ImVec2(0,0));
}

void GroupNodeGui::drawExportedFakeNodes(NodeView* fw) {
    if (!isExpanded()) return;

    ContextParam & node_param = m_params[fw->getContextId()];
    float x0 = node_param.position[0] + size_padding_x(); // bord gauche du groupe
    float y0 = node_param.position[1] + m_header_size[1] + 5; // juste sous le header

    float spacing_y = 25.0f; // espace vertical entre les nœuds

    // --- Inputs exportés (à gauche) ---
    float y = y0;
    for (auto& node : m_node_ordered_input) {
        node->draw(fw,x0,y);
        y += spacing_y;
    }

    // --- Outputs exportés (à droite) ---
    y = y0;
    for (auto& node : m_node_ordered_output) {
        node->draw(fw,x0+node_param.size[0]-55,y);
        y += spacing_y;
    }
}

void GroupNodeGui::do_draw(NodeView * fw) {
    Vec4f c = (fw->getGroupingGroup() == this) ? Vec4f(0, 1.0, 0, 0.9) : getColor(fw);
    ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));

    ContextParam & node_param = m_params[fw->getContextId()];

    ed::BeginNode(getId());

    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));

    ImVec2 posc = ImGui::GetCursorPos();

    m_header_size[0] = drawHeader(node_param.size[0]) + 30 + size_padding_x();
    m_header_size[1] = ImGui::GetCursorPosY() - posc.y + size_padding_y();

    if (!isExpanded()) {
        draw_external_pins(fw);
        node_param.size = { m_header_size[0], m_header_size[1]};
    } else {
        if (! ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            fit_size_to_childs(fw);
        }
        ImGui::Dummy(ImVec2(node_param.size[0]-size_padding_x(),0));
    }

    ImVec2 p0 = ImVec2(node_param.position[0],node_param.position[1]);
    ImVec2 p1 = p0 + ImVec2(node_param.size[0],node_param.size[1]);
    ImGui::GetWindowDrawList()->AddRectFilled(
        p0,p1,
        ImColor(c[0],c[1],c[2],0.2), ImGui::GetTextLineHeight() * 1.0,ImDrawFlags_RoundCornersAll);

    ed::EndNode();

    ed::PopStyleColor();

    if (isExpanded()) {
        show_nodes(fw);
        drawExportedFakeNodes(fw);
    }
}

GroupNodeGui * GroupNodeGui::can_group(const std::string & cid, ax::NodeEditor::NodeId id,  NodeView * fw) {
    if (! isInContext(cid)) return NULL;
    if (getId() == id) return NULL;

    ContextParam & node_param = m_params[fw->getContextId()];

    auto pos = ed::ScreenToCanvas(ImGui::GetMousePos());
    auto g_pos = ImVec2(node_param.position[0],node_param.position[1]);
    auto g_sz = ImVec2(node_param.size[0],node_param.size[1]);

    if (pos[0]<g_pos.x) return NULL;
    if (pos[0]>g_pos.x+g_sz.x) return NULL;
    if (pos[1]<g_pos.y) return NULL;
    if (pos[1]>g_pos.y+g_sz.y) return NULL;

    auto c = getChilds();
    for (auto it=c.cbegin();it!=c.cend();it++) {
        if (GroupNodeGui * g = dynamic_cast<GroupNodeGui*>(*it)) {
            auto res = g->can_group(cid,id,fw);
            if (res) return res;
        }
    }

    return this;
}

const std::set<BaseNodeGui *> &GroupNodeGui::getChilds() const {
    return m_childs;
}

void GroupNodeGui::setGroup(NodeView * fw, const std::set<BaseNodeGui*> & selectedNodes) {
    for (auto it = selectedNodes.cbegin();it!=selectedNodes.cend();it++) {
        BaseNodeGui* gui = (*it);
        
        auto current_group = NodeEditor::getContext()->getGroup(gui);
        if (current_group) current_group->ungroup(fw,gui);

        gui->setGroup(getGroupId());
    }
    fit_size_to_childs(fw);
}

void GroupNodeGui::show_nodes(NodeView * fw) {
    ContextParam & node_param = m_params[fw->getContextId()];
    auto model_grouped_nodes = getChilds();
    auto z_group = ed::GetNodeZPosition(getId());

    for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
        auto gui = *it;

        if (!gui->hasParam(fw->getContextId())) {
            //Automatic created nodes !
            gui->setPosition(fw->getContextId(),Vec2d(node_param.position[0]+10,
                                                      node_param.position[1]+m_header_size[1]+20));

        }

        if (fw->getContextId().empty() || gui->isInContext(fw->getContextId())) {
            ed::SetNodeZPosition(gui->getId(),z_group+1);

            auto c = this->getColor(fw);
            ed::PushStyleColor(ed::StyleColor_NodeBorder, ImVec4(c[0],c[1],c[2],255));
            ed::PushStyleVar(ed::StyleVar_NodeBorderWidth,3);
            gui->do_draw(fw);
            ed::PopStyleColor();
            ed::PopStyleVar();
        }
    }
}

float GroupNodeGui::drawHeader(float size) {
    return doDrawHeader(size, p_name.getValue().c_str());
}

}
