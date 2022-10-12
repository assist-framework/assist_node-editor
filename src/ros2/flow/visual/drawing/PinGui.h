#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/model/Links.h>
#include <external_imgui-node-editor.h>

namespace ros2::flow::visual {

class ConnectionsList;

class GuiPinData : public flow::InternalDataContainer::InternalData {
public:

    GuiPinData()
    : m_ID(this) {}

    virtual ~GuiPinData() { }

    inline ed::PinId getId() const { return m_ID; }

    virtual bool canConnect(GuiPinData * p) = 0;

    virtual void connect(GuiPinData * p) = 0;

    virtual void disconnect(GuiPinData * p) = 0;

    virtual bool isConnected() = 0;

    virtual void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder,double w) = 0;

    void DrawPinIcon(const std::type_info & type_info, int alpha = 255) {
        ax::Widgets::IconType iconType = ax::Widgets::IconType::Circle;
//        ImColor  color = GetIconColor(pin.Type);
//        color.Value.w = alpha / 255.0f;
//        switch (pin.Type)
//        {
//            case PinType::Flow:     iconType = IconType::Flow;   break;
//            case PinType::Bool:     iconType = IconType::Circle; break;
//            case PinType::Int:      iconType = IconType::Circle; break;
//            case PinType::Float:    iconType = IconType::Circle; break;
//            case PinType::String:   iconType = IconType::Circle; break;
//            case PinType::Object:   iconType = IconType::Circle; break;
//            case PinType::Function: iconType = IconType::Circle; break;
//            case PinType::Delegate: iconType = IconType::Square; break;
//            default:
//                return;
//        }

        int type = type_info.hash_code();
        unsigned char R = (type & 0xff);
        unsigned char G = (type & 0xff00) >> 8;
        unsigned char B = (type & 0xff0000) >> 16;

        const int s_PinIconSize = 24;
        ImColor color(R, G, B);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, isConnected(), color, ImColor(32, 32, 32, alpha));
    }

    virtual void validateConnections(ConnectionsList & c) = 0;

protected:
    ed::PinId m_ID;
};

class ConnectionsList {
public:
    class Connection {
    public:
        typedef std::shared_ptr<Connection> SPtr;

        Connection(GuiPinData * in,GuiPinData * out)
        : m_in(in)
        , m_out(out)
        , m_ID(this)
        , m_valid(true) {}

        virtual ~Connection() { }

        bool equal(const GuiPinData * in,const GuiPinData * out) {
            return in == m_in && out == m_out;
        }

        const GuiPinData * getInput() { return m_in; }

        const GuiPinData * getOutput() { return m_out; }

        ed::LinkId getID() { return m_ID; }

        ed::PinId getStartPinID() { return m_in->getId(); }

        ed::PinId getEndPinID() { return m_out->getId(); }

        bool isValid() { return m_valid; }

        void invalidate() { m_valid = false; }

        void validate() { m_valid = true; }

        void disconnect() { m_in->disconnect(m_out); }

    private:
        GuiPinData * m_in;
        GuiPinData * m_out;
        ed::LinkId m_ID;

        bool m_valid;
    };

    void beginStep() {
        for (auto it=m_connections.cbegin();it!=m_connections.cend();it++) {
            (*it)->invalidate();
        }
    }

    void validate(GuiPinData * src, GuiPinData * dst) {
        if (src == NULL) return;
        if (dst == NULL) return;

        for (auto it=m_connections.cbegin();it!=m_connections.cend();it++) {
            Connection::SPtr c = *it;

            if ((c->getInput() == src && c->getOutput() == dst) ||
                (c->getInput() == dst && c->getOutput() == src)) {
                c->validate();
                return;
            }
        }

        m_connections.insert(Connection::SPtr(new Connection(src,dst)));
    }

    void endStep() {
        for (auto it=m_connections.cbegin();it!=m_connections.cend();it++) {
            if (! (*it)->isValid())
                m_connections.erase(it++);
        }
    }

    void draw() {
        for (auto it=m_connections.cbegin();it!=m_connections.cend();it++) {
            auto link = *it;

            ImColor color_link(255,255,255);

            ed::Link(link->getID(),
                     link->getStartPinID(),
                     link->getEndPinID(),
                     color_link, 2.0f);
        }
    }

private:
    std::set<Connection::SPtr> m_connections;
};

class DataNodeLinkIn : public GuiPinData {
public:

    virtual ~DataNodeLinkIn() { }

    DataNodeLinkIn(flow::BaseDataNode * owner)
    : m_dataNode(owner) {}

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    bool isConnected() override;

    void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & /*builder*/,double /*w*/) override {
        auto alpha = ImGui::GetStyle().Alpha;

        ed::BeginPin(m_ID, ed::PinKind::Input);
//        ed::PinPivotAlignment(ImVec2(1.0f, 0.5f));
//        ed::PinPivotSize(ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        DrawPinIcon(m_dataNode->getTypeInfo());

//        ImGui::PopStyleVar();
        ed::EndPin();
    }

    flow::BaseDataNode * getData() { return m_dataNode; }

    void validateConnections(ConnectionsList & c) override;

private:
    flow::BaseDataNode * m_dataNode;
};

class DataNodeLinkOut : public GuiPinData {
public:

    virtual ~DataNodeLinkOut() { }

    DataNodeLinkOut(flow::BaseDataNode * owner)
    : m_dataNode(owner) {}

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    bool isConnected() override;

    void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & /*builder*/,double /*w*/) override {
        auto alpha = ImGui::GetStyle().Alpha;

        ed::BeginPin(m_ID, ed::PinKind::Output);
        ed::PinPivotAlignment(ImVec2(1.0f, 0.5f));
        ed::PinPivotSize(ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        DrawPinIcon(m_dataNode->getTypeInfo());

        ImGui::PopStyleVar();
        ed::EndPin();
    }

    flow::BaseDataNode * getData() { return m_dataNode; }

    void validateConnections(ConnectionsList & c) override;

private:
    flow::BaseDataNode * m_dataNode;
};

class TaskPinGuiInput : public GuiPinData {
public:

    virtual ~TaskPinGuiInput() { }

    TaskPinGuiInput(flow::BaseDataLink * link)
    : m_link(link) {}

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    bool isConnected() override;

    void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder,double w) override {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + w);

        auto alpha = ImGui::GetStyle().Alpha;

        builder.Output(m_ID);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        if (!m_link->getName().empty()) {
            ImGui::TextUnformatted(m_link->getName().c_str());
        }

        ImGui::SameLine(0);

        DrawPinIcon(m_link->getTypeInfo(), (int)(alpha * 255));

        ImGui::PopStyleVar();
        builder.EndOutput();
    }

    flow::BaseDataLink * getLink() { return m_link; }

    void validateConnections(ConnectionsList & c) override;

protected:
    flow::BaseDataLink * m_link;
};


class TaskPinGuiOutput : public GuiPinData {
public:

    TaskPinGuiOutput(flow::BaseDataLink * link)
    : m_link(link) {}

    virtual ~TaskPinGuiOutput() { }

    bool canConnect(GuiPinData * p) override;

    void connect(GuiPinData * p) override;

    void disconnect(GuiPinData * p) override;

    bool isConnected() override;

    void draw(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder,double w) override {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + w);

        auto alpha = ImGui::GetStyle().Alpha;

        builder.Output(m_ID);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        if (!m_link->getName().empty()) {
            ImGui::TextUnformatted(m_link->getName().c_str());
        }

        ImGui::SameLine(0);

        DrawPinIcon(m_link->getTypeInfo());

        ImGui::PopStyleVar();
        builder.EndOutput();
    }

    flow::BaseDataLink * getLink() { return m_link; }

    void validateConnections(ConnectionsList & c) override;

protected:
    flow::BaseDataLink * m_link;
};


}

