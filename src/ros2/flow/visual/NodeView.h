#pragma once

#include <ros2/flow/visual/FlowView.h>

#include <string>
#include <vector>
#include <map>
#include <algorithm>

#include <ros2/flow/visual/drawing/BaseNodeGui.h>
#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/model/DataNode.h>
#include <ros2/flow/ObjectFactory.h>
#include <ros2/flow/graphics/GraphicsData.h>
#include <ros2/flow/visual/drawing/NodeTaskGui.h>
#include <ros2/flow/visual/drawing/DataNodeGui.h>
#include <imgui_node_editor_internal.h>

namespace ros2::flow::visual {

class NodeView : public GuiItem {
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
    }

    void menuDelete(FlowView * fw) {
        if (ed::BeginDelete())
        {
            ed::LinkId linkId = 0;
            while (ed::QueryDeletedLink(&linkId))
            {
                if (ed::AcceptDeletedItem()) {
                    ConnectionsList::Connection * c = linkId.AsPointer<ConnectionsList::Connection>();
                    c->disconnect();
                }
            }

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
    }

    void contextMenu(FlowView * fw) {
        auto openPopupPosition = ImGui::GetMousePos();
        ed::Suspend();

        if (ed::ShowBackgroundContextMenu()) {
            ImGui::OpenPopup("Create New Node");
        }

        ed::Resume();

        ed::Suspend();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));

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
                                auto data = node->internalData().get_or_create<graphics::GraphicsObject>(node);
                                data->setPosition(newNodePostion.x,newNodePostion.y);
//                                ed::SetNodePosition(ed::NodeId(gui), newNodePostion);
                            }
                        } else {
                            if (ImGui::BeginMenu(it2->first.c_str())) {
                                for (auto it3=it2->second.cbegin();it3!=it2->second.cend();it3++) {
                                    flow::ClassEntry entry = it3->second;

                                    if (ImGui::MenuItem(entry._templateName.c_str())) {
                                        flow::BaseNode * node = flow::ObjectFactory::getInstance()->createObject(entry,fw->m_context);
                                        auto data = node->internalData().get_or_create<graphics::GraphicsObject>(node);
//                                        BaseNodeGui * gui = BaseNodeGui::getGuiData(node);
//                                        if (! gui) std::cerr << "Cannot create guidata" << std::endl;
//                                        else ed::SetNodePosition(ed::NodeId(gui), newNodePostion);
                                        data->setPosition(newNodePostion.x,newNodePostion.y);
                                    }
                                }
                                ImGui::EndMenu();
                            }
                        }
                    }
                    ImGui::EndMenu();
                }
            }

            if (ImGui::MenuItem("Comment")) {
                CommentGui * comment = new CommentGui();
                fw->m_comments.insert(comment);
                ed::SetNodePosition(comment->getId(), newNodePostion);
            }

            ImGui::EndPopup();
        } else strcpy(buffer,"");

        ImGui::PopStyleVar();

        ed::Resume();
    }



    void draw(FlowView * fw) override {
        ImGui::SetCursorPos(ImVec2(fw->m_leftPaneWidth_1+12.0f,0));

        //first we invalidate all connections
        m_connections.beginStep();

        ed::Begin("Node editor", ImVec2(fw->m_center_width, 0));
        {
            for (auto it = fw->m_context->getObjects().cbegin();it!=fw->m_context->getObjects().cend();it++) {
                ros2::flow::BaseNode * node = *it;

                BaseNodeGui * gui = BaseNodeGui::getGuiNode(fw,node);
                if (gui) {
                    gui->draw(fw);
                    gui->validateConnections(m_connections); //we validate all active connections
                }
            }

            for (auto it=fw->m_comments.cbegin();it!=fw->m_comments.cend();it++) {
                (*it)->draw(fw);
            }
        }

        //first we invalidate all connections
        m_connections.endStep();

        m_connections.draw(fw);

        mouseClickPorts(fw);
        menuDelete(fw);
        contextMenu(fw);

        ed::End();

        processActions(fw);
    }

    void processActions(FlowView * fw) {
        auto action = ((ax::NodeEditor::Detail::EditorContext*) fw->m_Editor)->GetCurrentAction();
        if (ax::NodeEditor::Detail::DragAction * a = dynamic_cast<ax::NodeEditor::Detail::DragAction*>(action)) {
            for (unsigned i=0;i<a->m_Objects.size();i++) {
                auto obj = a->m_Objects[i]->ID().AsPointer<BaseNodeGui>();
                obj->dragAction();
            }
        } else if (ax::NodeEditor::Detail::SizeAction * a = dynamic_cast<ax::NodeEditor::Detail::SizeAction*>(action)) {
            auto obj = a->m_SizedNode->ID().AsPointer<BaseNodeGui>();
            obj->resizeAction();
        }
    }


private:
    ConnectionsList m_connections;
    char buffer[128];

};

}
