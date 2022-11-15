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
#include <ros2/flow/visual/drawing/Connection.h>

namespace ros2::flow::visual {

class NodeView : public GuiItem {
public:

    NodeView() {
        m_startLinkPin = NULL;
        m_endLinkPin = NULL;
    }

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
                        m_startLinkPin = startPin;
                        m_endLinkPin = endPin;
                    } else {
                        showLabel("x Incompatible Pin Type", ImColor(45, 32, 32, 180));
                        ed::RejectNewItem(ImColor(255, 128, 128), 1.0f);
                        m_startLinkPin = nullptr;
                        m_endLinkPin = nullptr;
                    }
                }
            } else {
                m_startLinkPin = nullptr;
                m_endLinkPin = nullptr;
            }
        } else {
            if (m_startLinkPin && m_endLinkPin) {
                m_startLinkPin->connect(m_endLinkPin);
            }
            m_startLinkPin = nullptr;
            m_endLinkPin = nullptr;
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
                    Connection * c = linkId.AsPointer<Connection>();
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
                        fw->getContext()->delObject(node_gui->getNode());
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
                                flow::BaseNode * node = flow::ObjectFactory::getInstance()->createObject(entry,fw->getContext());
                                auto data = node->internalData().get_or_create<graphics::GraphicsData>(node);
                                data->setPosition(newNodePostion.x,newNodePostion.y);
//                                ed::SetNodePosition(ed::NodeId(gui), newNodePostion);
                            }
                        } else {
                            if (ImGui::BeginMenu(it2->first.c_str())) {
                                for (auto it3=it2->second.cbegin();it3!=it2->second.cend();it3++) {
                                    flow::ClassEntry entry = it3->second;

                                    if (ImGui::MenuItem(entry._templateName.c_str())) {
                                        flow::BaseNode * node = flow::ObjectFactory::getInstance()->createObject(entry,fw->getContext());
                                        auto data = node->internalData().get_or_create<graphics::GraphicsData>(node);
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

//            if (ImGui::MenuItem("Comment")) {
//                CommentGui * comment = new CommentGui();
//                fw->getComments().insert(std::shared_ptr<CommentGui>(comment));
//                ed::SetNodePosition(comment->getId(), newNodePostion);
//            }

            ImGui::EndPopup();
        } else strcpy(buffer,"");

        ImGui::PopStyleVar();

        ed::Resume();
    }

    BaseNodeGui * getGuiItem(flow::BaseNode * node) {
        BaseNodeGui * gui = node->internalData().get<BaseNodeGui>();
        if (gui) return gui;

        if (TaskNode* tn = dynamic_cast<TaskNode*>(node)) {
            node->internalData().set<BaseNodeGui>(new NodeTaskGui(tn));
        } else if (BaseDataNode * dn = dynamic_cast<BaseDataNode*>(node)) {
            node->internalData().set<BaseNodeGui>(new DataNodeGui(dn));
        }

        return node->internalData().get<BaseNodeGui>();
    }

    void draw(FlowView * fw) override {
        ed::Begin("Node editor", ImVec2(0, 0));

        for (auto it=fw->getContext()->getObjects().cbegin();it!=fw->getContext()->getObjects().cend();it++) {
            BaseNodeGui * gui = getGuiItem(*it);

            if (gui)
                gui->draw(fw);
        }

//        for (auto it=fw->getComments().cbegin();it!=fw->getComments().cend();it++) {
//            (*it)->draw(fw);
//        }

//        for (auto it=fw->getComponents().cbegin();it!=fw->getComponents().cend();it++) {
//            it->second->draw(fw);
//        }

//        for (auto it=fw->getConnections().cbegin();it!=fw->getConnections().cend();it++) {
//            (*it)->draw(fw);
//        }

        mouseClickPorts(fw);
        menuDelete(fw);
        contextMenu(fw);

        ed::End();

        processActions(fw);
    }

    void processActions(FlowView * fw) {
        auto action = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetCurrentAction();
        if (action == NULL) return;

        if (ax::NodeEditor::Detail::DragAction * a = action->AsDrag()) {
            for (unsigned i=0;i<a->m_Objects.size();i++) {
                auto obj = a->m_Objects[i]->ID().AsPointer<BaseNodeGui>();
                obj->dragAction(fw);
            }
        } else if (ax::NodeEditor::Detail::SizeAction * a = action->AsSize()) {
            auto obj = a->m_SizedNode->ID().AsPointer<BaseNodeGui>();
            obj->resizeAction(fw);
        } /*else if (ax::NodeEditor::Detail::SelectAction * a = action->AsSelect()) {
            for (unsigned i=0;i<a->m_CandidateObjects.size();i++) {
                auto obj = a->m_CandidateObjects[i]->ID().AsPointer<BaseNodeGui>();
                obj->selectAction(fw);
            }
        }*/
    }

    void save(const std::string & filename, FlowView * fw) override {
        std::cout << "save" << filename << ".view " << std::endl;
        Mat3x3d R;
        Vec4d T;
        graphics::SceneView::save(filename + ".view", fw->getContext(),R,T);
    }

    void load(const std::string & filename, FlowView * fw) override {
        std::cout << "load" << filename << ".view (not yet implemented)" << std::endl;

    }

private:
    GuiPinData * m_startLinkPin;
    GuiPinData * m_endLinkPin;

    char buffer[128];

};

}
