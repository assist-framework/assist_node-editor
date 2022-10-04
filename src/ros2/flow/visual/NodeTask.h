#pragma once

#include <external_imgui-node-editor.h>

#include <ros2/flow/Node.h>
#include <ros2/flow/visual/FlowView.h>

namespace ros2::flow::visual {

class NodeGuiData : public flow::InternalDataContainer::InternalData {
public:

    virtual void draw_node(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) = 0;

    virtual ed::NodeId getId() = 0;

    virtual std::string getName() = 0;

    void draw_menu(bool isSelected) {
        ImGui::PushID(getId().AsPointer());
//            auto start = ImGui::GetCursorScreenPos();

//            if (const auto progress = GetTouchProgress(node.ID))
//            {
//                ImGui::GetWindowDrawList()->AddLine(
//                    start + ImVec2(-8, 0),
//                    start + ImVec2(-8, ImGui::GetTextLineHeight()),
//                    IM_COL32(255, 0, 0, 255 - (int)(255 * progress)), 4.0f);
//            }


        if (ImGui::Selectable((getName() + "##" + std::to_string(reinterpret_cast<uintptr_t>(getId().AsPointer()))).c_str(), &isSelected))
        {
            if (ImGui::GetIO().KeyCtrl)
            {
                if (isSelected)
                    ed::SelectNode(getId(), true);
                else
                    ed::DeselectNode(getId());
            }
            else
                ed::SelectNode(getId(), false);

            ed::NavigateToSelection();
        }
//            if (ImGui::IsItemHovered() && !node.State.empty())
//                ImGui::SetTooltip("State: %s", node.State.c_str());

        ImGui::PopID();
    }

    static inline NodeGuiData * getGuiData(flow::Node * node);

};

class PinGuiData : public flow::InternalDataContainer::InternalData {
public:

    virtual void draw_pin_in(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) = 0;

    virtual void draw_pin_out(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) = 0;

    static inline PinGuiData * getGuiData(flow::BaseDataLink * node);
};

class NodeTaskGui : public NodeGuiData {
public:

    NodeTaskGui(flow::TaskNode * node, ImColor color = ImColor(255, 255, 255))
    : m_node(node)
    , ID(ed::NodeId(node))
    , Color(color)
    {}

    ed::NodeId getId() override { return ID; }

    std::string getName() override { return m_node->getName(); }

    void draw_node(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) override {
        builder.Begin(ID);
            builder.Header(Color);
                ImGui::TextUnformatted(m_node->getName().c_str());
                ImGui::Dummy(ImVec2(0, 28));

            builder.EndHeader();

            for (auto it=m_node->getInput().cbegin();it!=m_node->getInput().cend();it++) {
                BaseDataLink * datalink = *it;

                PinGuiData * gui = PinGuiData::getGuiData(datalink);
                if (gui) gui->draw_pin_in(builder);
            }

            for (auto it=m_node->getOutput().cbegin();it!=m_node->getOutput().cend();it++) {
                BaseDataLink * datalink = *it;

                PinGuiData * gui = PinGuiData::getGuiData(datalink);
                if (gui) gui->draw_pin_out(builder);
            }
        builder.End();
    }

    flow::TaskNode * m_node;
    ed::NodeId ID;
    ImColor Color;
    ImVec2 Size;
};


class NodeDataGui : public NodeGuiData {
public:
    NodeDataGui(flow::BaseDataNode * node, ImColor color = ImColor(255, 0, 0))
    : m_data(node)
    , ID(ed::NodeId(node))
    , ID_input(node->getInputLink())
    , ID_output(node->getOutputLink())
    , Color(color)
    {}

    ed::NodeId getId() override { return ID; }

    std::string getName() override { return m_data->getName(); }

    void draw_node(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) override {
        builder.Begin(ID);
        builder.Header(Color);

        auto alpha = ImGui::GetStyle().Alpha;

        ed::BeginPin(ID_input, ed::PinKind::Input);
        ed::PinPivotAlignment(ImVec2(1.0f, 0.5f));
        ed::PinPivotSize(ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        DrawPinIcon(m_data->isInputConnected(), 255);

        ImGui::PopStyleVar();
        ed::EndPin();

//        ImGui::BeginVertical("Vertical Data", ImVec2(0, 28));

        auto textWidth = ImGui::CalcTextSize(m_data->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + textWidth * 0.5f - 20.0);

        ImGui::TextUnformatted("Data");
        ImGui::TextUnformatted(m_data->getName().c_str());

//        ImGui::EndVertical();

        ed::BeginPin(ID_output, ed::PinKind::Output);
        ed::PinPivotAlignment(ImVec2(1.0f, 0.5f));
        ed::PinPivotSize(ImVec2(0, 0));
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        DrawPinIcon(m_data->isOutputConnected(), 255);

        ImGui::PopStyleVar();
        ed::EndPin();


        builder.EndHeader();
        builder.End();
    }

    void DrawPinIcon(bool connected, int alpha) {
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


//        bool connected = m_data->isConnected();
        static const int s_PinIconSize = 24;
        ImColor color(255, 0, 0);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));
    }

    flow::BaseDataNode * m_data;
    ed::NodeId ID;
    ed::PinId ID_input,ID_output;
    ImColor Color;
    ImVec2 Size;
};

class DataLinkGui : public PinGuiData {
public:

    DataLinkGui(flow::BaseDataLink * link, ImColor color = ImColor(255, 255, 255))
    : m_link(link)
    , ID(ed::PinId(link))
    , Color(color)
    {}

    void draw_pin_in(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) override {
        auto alpha = ImGui::GetStyle().Alpha;

        builder.Input(ID);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
        DrawPinIcon((int)(alpha * 255));

        if (!m_link->getName().empty()) {
            ImGui::TextUnformatted(m_link->getName().c_str());
        }

        ImGui::PopStyleVar();
        builder.EndInput();
    }

    void draw_pin_out(ax::NodeEditor::Utilities::BlueprintNodeBuilder & builder) override {
        auto alpha = ImGui::GetStyle().Alpha;

        builder.Output(ID);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

        if (!m_link->getName().empty()) {
            ImGui::TextUnformatted(m_link->getName().c_str());
        }

        DrawPinIcon((int)(alpha * 255));

        ImGui::PopStyleVar();
        builder.EndOutput();
    }

    void DrawPinIcon(int alpha) {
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


        bool connected = m_link->isConnected();
        static const int s_PinIconSize = 24;
        ImColor color(255, 0, 0);
        ax::Widgets::Icon(ImVec2(s_PinIconSize, s_PinIconSize), iconType, connected, color, ImColor(32, 32, 32, alpha));
    }

    flow::BaseDataLink * m_link;
    ed::PinId ID;
    ImColor Color;
    ImVec2 Size;
};


#define IMGUI_MAGIC_KEY 1321654643

NodeGuiData * NodeGuiData::getGuiData(flow::Node * node) {
    flow::InternalDataContainer::InternalData * data = node->getInternalData(IMGUI_MAGIC_KEY);

    if (data == NULL) {
        if (TaskNode* tn = dynamic_cast<TaskNode*>(node)) {
            NodeTaskGui * nt = new NodeTaskGui(tn);
            node->setInternalData(IMGUI_MAGIC_KEY,std::shared_ptr<ros2::flow::Node::InternalData>(nt));
            return nt;
        } else if (BaseDataNode * dn = dynamic_cast<BaseDataNode*>(node)) {
            NodeDataGui * nt = new NodeDataGui(dn);
            node->setInternalData(IMGUI_MAGIC_KEY,std::shared_ptr<ros2::flow::Node::InternalData>(nt));
            return nt;
        }
    }

    return dynamic_cast<NodeGuiData*>(data);
}

PinGuiData * PinGuiData::getGuiData(flow::BaseDataLink * datalink) {
    flow::InternalDataContainer::InternalData * data = datalink->getInternalData(IMGUI_MAGIC_KEY);

    if (data == NULL) {
        DataLinkGui * nt = new DataLinkGui(datalink);
        datalink->setInternalData(IMGUI_MAGIC_KEY,std::shared_ptr<ros2::flow::Node::InternalData>(nt));
        return nt;
    }

    return dynamic_cast<PinGuiData*>(data);
}


}

