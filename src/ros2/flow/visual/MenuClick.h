#pragma once

#include <memory>
#include <ros2/flow/Context.h>
#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/ObjectFactory.h>

#include <ros2/flow/visual/drawing/BaseNodeGui.h>

namespace ros2::flow::visual {

class MenuClick : public GuiItem {
public:

#if 0
    static Node* SpawnInputActionNode()
    {
        s_Nodes.emplace_back(GetNextId(), "InputAction Fire", ImColor(255, 128, 128));
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "", PinType::Delegate);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "Pressed", PinType::Flow);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "Released", PinType::Flow);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnBranchNode()
    {
        s_Nodes.emplace_back(GetNextId(), "Branch");
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "", PinType::Flow);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Condition", PinType::Bool);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "True", PinType::Flow);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "False", PinType::Flow);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnDoNNode()
    {
        s_Nodes.emplace_back(GetNextId(), "Do N");
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Enter", PinType::Flow);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "N", PinType::Int);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Reset", PinType::Flow);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "Exit", PinType::Flow);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "Counter", PinType::Int);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnOutputActionNode()
    {
        s_Nodes.emplace_back(GetNextId(), "OutputAction");
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Sample", PinType::Float);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "Condition", PinType::Bool);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Event", PinType::Delegate);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnPrintStringNode()
    {
        s_Nodes.emplace_back(GetNextId(), "Print String");
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "", PinType::Flow);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "In String", PinType::String);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "", PinType::Flow);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnMessageNode()
    {
        s_Nodes.emplace_back(GetNextId(), "", ImColor(128, 195, 248));
        s_Nodes.back().Type = NodeType::Simple;
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "Message", PinType::String);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnSetTimerNode()
    {
        s_Nodes.emplace_back(GetNextId(), "Set Timer", ImColor(128, 195, 248));
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "", PinType::Flow);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Object", PinType::Object);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Function Name", PinType::Function);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Time", PinType::Float);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Looping", PinType::Bool);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "", PinType::Flow);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnLessNode()
    {
        s_Nodes.emplace_back(GetNextId(), "<", ImColor(128, 195, 248));
        s_Nodes.back().Type = NodeType::Simple;
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "", PinType::Float);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "", PinType::Float);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "", PinType::Float);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnWeirdNode()
    {
        s_Nodes.emplace_back(GetNextId(), "o.O", ImColor(128, 195, 248));
        s_Nodes.back().Type = NodeType::Simple;
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "", PinType::Float);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "", PinType::Float);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "", PinType::Float);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnTraceByChannelNode()
    {
        s_Nodes.emplace_back(GetNextId(), "Single Line Trace by Channel", ImColor(255, 128, 64));
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "", PinType::Flow);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Start", PinType::Flow);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "End", PinType::Int);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Trace Channel", PinType::Float);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Trace Complex", PinType::Bool);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Actors to Ignore", PinType::Int);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Draw Debug Type", PinType::Bool);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "Ignore Self", PinType::Bool);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "", PinType::Flow);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "Out Hit", PinType::Float);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "Return Value", PinType::Bool);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnTreeSequenceNode()
    {
        s_Nodes.emplace_back(GetNextId(), "Sequence");
        s_Nodes.back().Type = NodeType::Tree;
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "", PinType::Flow);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "", PinType::Flow);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnTreeTaskNode()
    {
        s_Nodes.emplace_back(GetNextId(), "Move To");
        s_Nodes.back().Type = NodeType::Tree;
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "", PinType::Flow);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnTreeTask2Node()
    {
        s_Nodes.emplace_back(GetNextId(), "Random Wait");
        s_Nodes.back().Type = NodeType::Tree;
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "", PinType::Flow);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnComment()
    {
        s_Nodes.emplace_back(GetNextId(), "Test Comment");
        s_Nodes.back().Type = NodeType::Comment;
        s_Nodes.back().Size = ImVec2(300, 200);

        return &s_Nodes.back();
    }

    static Node* SpawnHoudiniTransformNode()
    {
        s_Nodes.emplace_back(GetNextId(), "Transform");
        s_Nodes.back().Type = NodeType::Houdini;
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "", PinType::Flow);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "", PinType::Flow);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }

    static Node* SpawnHoudiniGroupNode()
    {
        s_Nodes.emplace_back(GetNextId(), "Group");
        s_Nodes.back().Type = NodeType::Houdini;
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "", PinType::Flow);
        s_Nodes.back().Inputs.emplace_back(GetNextId(), "", PinType::Flow);
        s_Nodes.back().Outputs.emplace_back(GetNextId(), "", PinType::Flow);

        BuildNode(&s_Nodes.back());

        return &s_Nodes.back();
    }


    MenuClick() {

    Node* node;
    node = MenuClick::SpawnInputActionNode();      ed::SetNodePosition(node->ID, ImVec2(-252, 220));
    node = MenuClick::SpawnBranchNode();           ed::SetNodePosition(node->ID, ImVec2(-300, 351));
    node = MenuClick::SpawnDoNNode();              ed::SetNodePosition(node->ID, ImVec2(-238, 504));
    node = MenuClick::SpawnOutputActionNode();     ed::SetNodePosition(node->ID, ImVec2(71, 80));
    node = MenuClick::SpawnSetTimerNode();         ed::SetNodePosition(node->ID, ImVec2(168, 316));

    node = MenuClick::SpawnTreeSequenceNode();     ed::SetNodePosition(node->ID, ImVec2(1028, 329));
    node = MenuClick::SpawnTreeTaskNode();         ed::SetNodePosition(node->ID, ImVec2(1204, 458));
    node = MenuClick::SpawnTreeTask2Node();        ed::SetNodePosition(node->ID, ImVec2(868, 538));

    node = MenuClick::SpawnComment();              ed::SetNodePosition(node->ID, ImVec2(112, 576));
    node = MenuClick::SpawnComment();              ed::SetNodePosition(node->ID, ImVec2(800, 224));

    node = MenuClick::SpawnLessNode();             ed::SetNodePosition(node->ID, ImVec2(366, 652));
    node = MenuClick::SpawnWeirdNode();            ed::SetNodePosition(node->ID, ImVec2(144, 652));
    node = MenuClick::SpawnMessageNode();          ed::SetNodePosition(node->ID, ImVec2(-348, 698));
    node = MenuClick::SpawnPrintStringNode();      ed::SetNodePosition(node->ID, ImVec2(-69, 652));

    node = MenuClick::SpawnHoudiniTransformNode(); ed::SetNodePosition(node->ID, ImVec2(500, -70));
    node = MenuClick::SpawnHoudiniGroupNode();     ed::SetNodePosition(node->ID, ImVec2(500, 42));

    ed::NavigateToContent();

    BuildNodes();

    s_Links.push_back(Link(GetNextLinkId(), s_Nodes[5].Outputs[0].ID, s_Nodes[6].Inputs[0].ID));
    s_Links.push_back(Link(GetNextLinkId(), s_Nodes[5].Outputs[0].ID, s_Nodes[7].Inputs[0].ID));

    s_Links.push_back(Link(GetNextLinkId(), s_Nodes[14].Outputs[0].ID, s_Nodes[15].Inputs[0].ID));


    }
#endif

    struct ClassInfo {
        std::string className;
        std::string templateName;
        std::string namespaceName;
    };

    std::string toLower(const std::string & str) {
        std::locale loc;
        std::string res = str;

        for (unsigned i=0;i<str.size();i++)
            res[i] = std::tolower(str[i],loc);

        return res;
    }

    std::map<std::string,std::vector<ClassInfo> > getFactoryMap(const std::string & buffer) {
        std::string filter = toLower(buffer);

        const std::map<std::string, ObjectFactory::ClassEntry::SPtr> & entries = flow::ObjectFactory::getInstance()->getEntries();
        std::map<std::string,std::vector<ClassInfo> > mapfactory;

        for (auto it=entries.cbegin();it!=entries.cend();it++) {
            flow::ObjectFactory::ClassEntry::SPtr entry = it->second;

            for (auto it=entry->creatorMap.cbegin();it!=entry->creatorMap.cend();it++) {
                if (! filter.empty()) {
                    std::string lowerclass = toLower(it->second->getClass()->className);
                    if (lowerclass.find(filter) == std::string::npos) continue;
                }

                ClassInfo info;
                info.namespaceName = it->second->getClass()->namespaceName;
                info.className = it->second->getClass()->className;
                info.templateName = it->second->getClass()->templateName;
                mapfactory[info.namespaceName].push_back(info);
            }
        }
        return mapfactory;
    }



    void mouseClickPorts(FlowView * fw) {
//#if 1
//        if (!fw->m_createNewNode)
//        {
            if (ed::BeginCreate(ImColor(255, 255, 255), 2.0f)) {
                auto showLabel = [](const char* label, ImColor color)
                {
                    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - ImGui::GetTextLineHeight());
                    auto size = ImGui::CalcTextSize(label);

                    auto padding = ImGui::GetStyle().FramePadding;
                    auto spacing = ImGui::GetStyle().ItemSpacing;

                    ImGui::SetCursorPos(ImGui::GetCursorPos() + ImVec2(spacing.x, -spacing.y));

                    auto rectMin = ImGui::GetCursorScreenPos() - padding;
                    auto rectMax = ImGui::GetCursorScreenPos() + size + padding;

                    auto drawList = ImGui::GetWindowDrawList();
                    drawList->AddRectFilled(rectMin, rectMax, color, size.y * 0.15f);
                    ImGui::TextUnformatted(label);
                };

                ed::PinId startPinId = 0, endPinId = 0;
                if (ed::QueryNewLink(&startPinId, &endPinId)) {
                    flow::BaseDataLink * startPin = (flow::BaseDataLink *) (startPinId.Get());
                    flow::BaseDataLink * endPin   = (flow::BaseDataLink *) (endPinId.Get()); //cast pointer address to basedata

                    if (startPin && endPin) {
                        if (startPin!=endPin && startPin->canConnect(endPin)) {
                            showLabel("+ Create Link", ImColor(32, 45, 32, 180));
                            ed::AcceptNewItem(ImColor(128, 255, 128), 4.0f);
                            fw->m_startLinkPin = startPin;
                            fw->m_endLinkPin = endPin;
                        } else {
                            showLabel("x Incompatible Pin Type", ImColor(45, 32, 32, 180));
                            ed::RejectNewItem(ImColor(255, 128, 128), 1.0f);
                            fw->m_startLinkPin = nullptr;
                            fw->m_endLinkPin = nullptr;
                        }
                    }
                } else {
                    fw->m_startLinkPin = nullptr;
                    fw->m_endLinkPin = nullptr;
                }
            } else {
                if (fw->m_startLinkPin && fw->m_endLinkPin) {
                    std::cout << "CREATING " << fw->m_startLinkPin->getName() << " --> " << fw->m_endLinkPin->getName() << std::endl;
                }
                fw->m_startLinkPin = nullptr;
                fw->m_endLinkPin = nullptr;
            }

            ed::EndCreate();

            if (ed::BeginDelete())
            {
//                ed::LinkId linkId = 0;
//                while (ed::QueryDeletedLink(&linkId))
//                {
//                    if (ed::AcceptDeletedItem())
//                    {
//                        auto id = std::find_if(s_Links.begin(), s_Links.end(), [linkId](auto& link) { return link.ID == linkId; });
//                        if (id != s_Links.end())
//                            s_Links.erase(id);
//                    }
//                }

//                ed::NodeId nodeId = 0;
//                while (ed::QueryDeletedNode(&nodeId))
//                {
//                    if (ed::AcceptDeletedItem())
//                    {
//                        auto id = std::find_if(s_Nodes.begin(), s_Nodes.end(), [nodeId](auto& node) { return node.ID == nodeId; });
//                        if (id != s_Nodes.end())
//                            s_Nodes.erase(id);
//                    }
//                }
            }
            ed::EndDelete();
//        }
    }

    void contextMenu(FlowView * fw) {
        auto openPopupPosition = ImGui::GetMousePos();
        ed::Suspend();

#if 0
        if (ed::ShowNodeContextMenu(&fw->m_contextNodeId))
            ImGui::OpenPopup("Node Context Menu");
        else if (ed::ShowPinContextMenu(&fw->m_contextPinId))
            ImGui::OpenPopup("Pin Context Menu");
        else if (ed::ShowLinkContextMenu(&fw->m_contextLinkId))
            ImGui::OpenPopup("Link Context Menu");
        else
#endif

        if (ed::ShowBackgroundContextMenu()) {
            ImGui::OpenPopup("Create New Node");
#if 0
            fw->m_newNodeLinkPin = nullptr;
#endif
        }
        ed::Resume();

        ed::Suspend();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));

#if 0
        if (ImGui::BeginPopup("Node Context Menu"))
        {
            auto node = FindNode(fw->m_contextNodeId);

            ImGui::TextUnformatted("Node Context Menu");
            ImGui::Separator();
            if (node)
            {
                ImGui::Text("ID: %p", node->ID.AsPointer());
                ImGui::Text("Type: %s", node->Type == NodeType::Blueprint ? "Blueprint" : (node->Type == NodeType::Tree ? "Tree" : "Comment"));
                ImGui::Text("Inputs: %d", (int)node->Inputs.size());
                ImGui::Text("Outputs: %d", (int)node->Outputs.size());
            }
            else
                ImGui::Text("Unknown node: %p", fw->m_contextNodeId.AsPointer());
            ImGui::Separator();
            if (ImGui::MenuItem("Delete"))
                ed::DeleteNode(fw->m_contextNodeId);
            ImGui::EndPopup();
        }

        if (ImGui::BeginPopup("Pin Context Menu"))
        {
            auto pin = FindPin(fw->m_contextPinId);

            ImGui::TextUnformatted("Pin Context Menu");
            ImGui::Separator();
            if (pin)
            {
                ImGui::Text("ID: %p", pin->ID.AsPointer());
                if (pin->Node)
                    ImGui::Text("Node: %p", pin->Node->ID.AsPointer());
                else
                    ImGui::Text("Node: %s", "<none>");
            }
            else
                ImGui::Text("Unknown pin: %p", fw->m_contextPinId.AsPointer());

            ImGui::EndPopup();
        }

        if (ImGui::BeginPopup("Link Context Menu"))
        {
            auto link = FindLink(fw->m_contextLinkId);

            ImGui::TextUnformatted("Link Context Menu");
            ImGui::Separator();
            if (link)
            {
                ImGui::Text("ID: %p", link->ID.AsPointer());
                ImGui::Text("From: %p", link->StartPinID.AsPointer());
                ImGui::Text("To: %p", link->EndPinID.AsPointer());
            }
            else
                ImGui::Text("Unknown link: %p", fw->m_contextLinkId.AsPointer());
            ImGui::Separator();
            if (ImGui::MenuItem("Delete"))
                ed::DeleteLink(fw->m_contextLinkId);
            ImGui::EndPopup();
        }
#endif

        if (ImGui::BeginPopup("Create New Node")) {
            auto newNodePostion = openPopupPosition;

            char buffer[128] = "";
            ImGui::InputText("##edit", buffer, 127);
            std::map<std::string,std::vector<ClassInfo> > mapfactory = getFactoryMap(std::string(buffer));

            for (auto it = mapfactory.cbegin();it!=mapfactory.cend();it++) {
                if (it->second.empty()) continue;

                if (ImGui::BeginMenu(it->first.c_str())) {
                    for (unsigned i=0;i<it->second.size();i++) {
                        if (ImGui::MenuItem(it->second[i].className.c_str())) {
                            const ClassInfo & info = it->second[i];
                            ros2::flow::BaseObjectDescription arg;
                            arg.className = info.className;
                            arg.templateName = info.templateName;
                            flow::Node * node = flow::ObjectFactory::getInstance()->createObject(fw->m_context,&arg);

                            BaseNodeGui * gui = BaseNodeGui::getGuiData(node);
                            if (! gui) std::cerr << "Cannot create guidata" << std::endl;
                            else ed::SetNodePosition(gui->getId(), newNodePostion);
                        }
                    }
                    ImGui::EndMenu();
                }
            }
            ImGui::EndPopup();
        }

        ImGui::PopStyleVar();

        ed::Resume();
    }

    void draw(FlowView * fw) override {
        mouseClickPorts(fw);
        contextMenu(fw);
    }

};

}

