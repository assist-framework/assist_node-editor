#pragma once

#include <memory>
#include <ros2/flow/Context.h>
#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/ObjectFactory.h>

#include <ros2/flow/visual/drawing/BaseNodeGui.h>

namespace ros2::flow::visual {

class MenuClick : public GuiItem {
public:

    std::string toLower(const std::string & str) {
        std::locale loc;
        std::string res = str;

        for (unsigned i=0;i<str.size();i++)
            res[i] = std::tolower(str[i],loc);

        return res;
    }

    std::map<std::string,std::map<std::string,std::map<std::string,ros2::flow::ClassEntry> > > getFactoryMap(const std::string & buffer) {
        std::string filter = toLower(buffer);

        auto & entries = flow::ObjectFactory::getInstance()->getEntries();
        std::map<std::string,std::map<std::string,std::map<std::string,ros2::flow::ClassEntry> > > mapfactory;

        for (auto it=entries.cbegin();it!=entries.cend();it++) {
            for (auto it2=it->second.cbegin();it2!=it->second.cend();it2++) {
                const flow::ClassEntry & entry = it2->second;

                if (! filter.empty()) {
                    std::string lowerclass = toLower(entry._classname);
                    if (lowerclass.find(filter) == std::string::npos) continue;
                }

                mapfactory[entry._namespace][entry._classname][entry._templateName] = entry;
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
                    GuiPinData * startPin = startPinId.AsPointer<GuiPinData>();
                    GuiPinData * endPin   = endPinId.AsPointer<GuiPinData>(); //cast pointer address to basedata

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
                    fw->m_startLinkPin->connect(fw->m_endLinkPin);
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

                ed::NodeId nodeId = 0;
                while (ed::QueryDeletedNode(&nodeId))
                {
                    if (ed::AcceptDeletedItem())
                    {
                        BaseNodeGui * node_gui = nodeId.AsPointer<BaseNodeGui>();
                        if (node_gui)
                            fw->m_context->delObject(node_gui->getNode());
                    }
                }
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


            ImGui::InputText("##edit", buffer, 127);
            std::map<std::string,//namespace
                    std::map<std::string,//class name
                            std::map<std::string,//templatename
                                    ros2::flow::ClassEntry> > >  mapfactory = getFactoryMap(std::string(buffer));

            for (auto it = mapfactory.cbegin();it!=mapfactory.cend();it++) {
                if (it->second.empty()) continue;

                if (ImGui::BeginMenu(it->first.c_str())) {

                    for (auto it2=it->second.cbegin();it2!=it->second.cend();it2++) {

                        if (it2->second.size()==1) {
                            flow::ClassEntry entry = it2->second.cbegin()->second;

                            if (ImGui::MenuItem(entry._classname.c_str())) {
                                flow::BaseNode * node = flow::ObjectFactory::getInstance()->createObject(entry,fw->m_context);
                                BaseNodeGui * gui = BaseNodeGui::getGuiData(node);
                                if (! gui) std::cerr << "Cannot create guidata" << std::endl;
                                else ed::SetNodePosition(ed::NodeId(gui), newNodePostion);
                            }
                        } else {
                            if (ImGui::BeginMenu(it2->first.c_str())) {
                                for (auto it3=it2->second.cbegin();it3!=it2->second.cend();it3++) {
                                    flow::ClassEntry entry = it3->second;

                                    if (ImGui::MenuItem(entry._templateName.c_str())) {
                                        flow::BaseNode * node = flow::ObjectFactory::getInstance()->createObject(entry,fw->m_context);
                                        BaseNodeGui * gui = BaseNodeGui::getGuiData(node);
                                        if (! gui) std::cerr << "Cannot create guidata" << std::endl;
                                        else ed::SetNodePosition(ed::NodeId(gui), newNodePostion);
                                    }
                                }
                                ImGui::EndMenu();
                            }
                        }
                    }
                    ImGui::EndMenu();
                }
            }
            ImGui::EndPopup();
        } else strcpy(buffer,"");

        ImGui::PopStyleVar();

        ed::Resume();
    }

    void draw(FlowView * fw) override {
        mouseClickPorts(fw);
        contextMenu(fw);
    }

private:
    char buffer[128];
};

}

