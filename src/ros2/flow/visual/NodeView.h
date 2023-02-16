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
#include <ros2/flow/visual/drawing/NodeTaskGui.h>
#include <ros2/flow/visual/drawing/DataNodeGui.h>
#include <imgui_node_editor_internal.h>
#include <ros2/flow/helper/XmlLoader.h>
#include <ros2/flow/helper/Scheduler.h>

namespace ros2::flow::visual {




class NodeView : public MainGuiItem {
public:

    NodeView() {
        m_startLinkPin = NULL;
        m_endLinkPin = NULL;
    }

	virtual std::string getName()
	{
		return std::string("NodeView");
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

				if((entry._classname == std::string("DataNode"))&&(entry._templateName.size()>6))
				{
					if(entry._templateName.substr(0,6)==std::string("ros2::"))
					{
						mapfactory[entry._templateName.substr(0,entry._templateName.find("::",7))][entry._classname][entry._templateName] = entry;
						continue;
					}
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
                    DataLinkGui * data = linkId.AsPointer<DataLinkGui>();

                    data->disconnect();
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
        static ImVec2 openPopupPosition;

        bool open = false;
        ed::Suspend();

        if (ed::ShowBackgroundContextMenu()) {
            open = true;
            ImGui::OpenPopup("Create New Node");
        }

        ed::Resume();

        if(open) openPopupPosition = ImGui::GetMousePos();


        ed::Suspend();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));

        if (ImGui::BeginPopup("Create New Node")) {

            ImGui::InputText("##edit", buffer, 127);
            std::map<std::string,//namespace
                    std::map<std::string,//class name
                            std::map<std::string,//templatename
                                    ros2::flow::ClassEntry> > >  mapfactory = getFactoryMap(std::string(buffer));

            for (auto it = mapfactory.cbegin();it!=mapfactory.cend();it++) {
                if (it->second.empty()) continue;

                if (ImGui::BeginMenu(it->first.c_str()))
				{

                    for (auto it2=it->second.cbegin();it2!=it->second.cend();it2++) {

                        if ((it2->second.size()==1) && (it2->second.cbegin()->second._classname!=std::string("DataNode"))) {
                            flow::ClassEntry entry = it2->second.cbegin()->second;

                            if (ImGui::MenuItem(entry._classname.c_str())) {

								flow::BaseNode * node = fw->getContext()->createObject(entry);

                                flow::TaskNode * taskNode;// = dynamic_cast<flow::TaskNode*>(node) ;
                                flow::BaseDataNode * dataNode;// = dynamic_cast<flow::BaseDataNode*>(node);
                                if(taskNode = dynamic_cast<flow::TaskNode*>(node)) //If it's a task
                                {
                                    NodeTaskGui* gui = new NodeTaskGui(taskNode);
                                    gui->setPosition(openPopupPosition.x,openPopupPosition.y);
                                    taskNode->internalData().set<BaseNodeGui>(gui);
                                }
                                else if (dataNode = dynamic_cast<flow::BaseDataNode*>(node))
                                {
                                    DataNodeGui* gui = new DataNodeGui(dataNode);
                                    gui->setPosition(openPopupPosition.x,openPopupPosition.y);
                                    dataNode->internalData().set<BaseNodeGui>(gui);
                                }
                            }
                        } else {
                            if (ImGui::BeginMenu(it2->first.c_str())) {
                                for (auto it3=it2->second.cbegin();it3!=it2->second.cend();it3++) {
                                    flow::ClassEntry entry = it3->second;
                                    if (ImGui::MenuItem(entry._templateName.c_str()))
									{
                                        flow::BaseNode * node = fw->getContext()->createObject(entry);

                                        flow::TaskNode * taskNode;// = dynamic_cast<flow::TaskNode*>(node) ;
                                        flow::BaseDataNode * dataNode;// = dynamic_cast<flow::BaseDataNode*>(node);

                                        if(taskNode = dynamic_cast<flow::TaskNode*>(node)) //If it's a task
                                        {
                                            NodeTaskGui* gui = new NodeTaskGui(taskNode);
                                            gui->setPosition(openPopupPosition.x,openPopupPosition.y);
                                            taskNode->internalData().set<BaseNodeGui>(gui);
                                        }
                                        else if (dataNode = dynamic_cast<flow::BaseDataNode*>(node))
                                        {
                                            DataNodeGui* gui = new DataNodeGui(dataNode);
                                            gui->setPosition(openPopupPosition.x,openPopupPosition.y);
                                            dataNode->internalData().set<BaseNodeGui>(gui);
                                        }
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

	void testKeys(FlowView * fw)
	{
		//Ctrl+D
		if(ImGuiMainWindow::WindowFrame::testCtrl_plus_Key(ImGuiKey_D))
		{

			m_copiedNodes = fw->selectedNodes();
			ImVec2 topLeft(std::numeric_limits<float>::max(),std::numeric_limits<float>::max());
			ImVec2 bottomRight(-std::numeric_limits<float>::max(),-std::numeric_limits<float>::max());
			for(ed::NodeId & edId : m_copiedNodes)
			{
				BaseNodeGui* nodeGui = edId.AsPointer<BaseNodeGui>()->getNode()->internalData().get<BaseNodeGui>();
				ImVec2 NodePose = ImVec2(nodeGui->getPosition().x(),nodeGui->getPosition().y());
				ImVec2 NodeSize = ed::GetNodeSize(nodeGui->getId());
				if(nodeGui)
				{
					if(NodePose.x<topLeft.x)
						topLeft.x = NodePose.x;
					if(NodePose.y<topLeft.y)
						topLeft.y = NodePose.y;

					if((NodePose+NodeSize).x>bottomRight.x)
						bottomRight.x = (NodePose+NodeSize).x;
					if((NodePose+NodeSize).y>bottomRight.y)
						bottomRight.y = (NodePose+NodeSize).y;
				}

			}


			ImVec2 copiedTopLeft = ImVec2(bottomRight.x,topLeft.y /*+ 0.2*(bottomRight.y-topLeft.y)*/);
			std::vector<ed::NodeId> copiedID;
			copiedID.reserve(m_copiedNodes.size());

			std::unordered_map<const TaskNode*,TaskNode*> taskParentChildMap;
			std::unordered_map<const BaseDataNode*,BaseDataNode*> dataParentChildMap;

			//Node creation
			for(ed::NodeId & edId : m_copiedNodes)
			{
				BaseNode* copiedNode = edId.AsPointer<BaseNodeGui>()->getNode()->duplicateToContext();

				BaseNodeGui* origNodeGui = edId.AsPointer<BaseNodeGui>()->getNode()->internalData().get<BaseNodeGui>();
				if(origNodeGui)
				{
					TaskNode *copiedTaskNode;
					BaseDataNode *copiedDataNode;
					if (copiedTaskNode = dynamic_cast<TaskNode *>(copiedNode))
					{
						taskParentChildMap[dynamic_cast<TaskNode *>(origNodeGui->getNode())] = copiedTaskNode;
						copiedTaskNode->internalData().set<BaseNodeGui>(new NodeTaskGui(copiedTaskNode));
					}
					else if (copiedDataNode = dynamic_cast<BaseDataNode *>(copiedNode))
					{
						dataParentChildMap[dynamic_cast<BaseDataNode *>(origNodeGui->getNode())] = copiedDataNode;
						copiedDataNode->internalData().set<BaseNodeGui>(new DataNodeGui(copiedDataNode));
					}

					copiedNode->internalData().get<BaseNodeGui>()->setPosition(ImVec2(origNodeGui->getPosition().x(),origNodeGui->getPosition().y())-topLeft + copiedTopLeft);

					copiedID.push_back(copiedNode->internalData().get<BaseNodeGui>()->getId());

				}
			}

			//link creation
			for(std::pair<const TaskNode*,TaskNode*> currPC : taskParentChildMap)
			{
				for(auto & link : currPC.first->getInputLinks())
				{
					BaseDataNode* linkedData = dynamic_cast<BaseDataNode*>(link->getLinked());
					if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
						flow::helper::getObjectFromName(link->getName(),currPC.second->getInputLinks())->connect(dataParentChildMap[linkedData]);

					BaseDataLinkInOut* linkedInout = dynamic_cast<BaseDataLinkInOut*>(link->getLinked());
					if(linkedInout && (taskParentChildMap.find(linkedInout->getOwner()) != taskParentChildMap.end()))
					{
						flow::helper::getObjectFromName(link->getName(),currPC.second->getInputLinks())->connect(flow::helper::getObjectFromName(linkedInout->getName(),taskParentChildMap[linkedInout->getOwner()]->getInOutputLinks()));
					}

				}
				for(auto & link : currPC.first->getOutputLinks())
				{
					BaseDataNode* linkedData = dynamic_cast<BaseDataNode*>(link->getLinked());
					if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
						flow::helper::getObjectFromName(link->getName(),currPC.second->getOutputLinks())->connect(dataParentChildMap[linkedData]);
				}
				for(auto & link : currPC.first->getInOutputLinks())
				{
					BaseDataNode* linkedData = dynamic_cast<BaseDataNode*>(link->getLinked());
					if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
					{
						flow::helper::getObjectFromName(link->getName(),currPC.second->getInOutputLinks())->connect(dataParentChildMap[linkedData]);
						continue;
					}

					BaseDataLinkInOut* linkedInout = dynamic_cast<BaseDataLinkInOut*>(link->getLinked());
					if(linkedInout && (taskParentChildMap.find(linkedInout->getOwner()) != taskParentChildMap.end()))
					{
						flow::helper::getObjectFromName(link->getName(),currPC.second->getInOutputLinks())->connect(flow::helper::getObjectFromName(linkedInout->getName(),taskParentChildMap[linkedInout->getOwner()]->getInOutputLinks()));
					}
				}
			}

			//TODO: Make node editor select the pasted nodes (not working currently)
			 helper::Scheduler::executeAsync( //To let Node-Editor draw it to instanciate it
					 [copiedID]()
					 {
						 ed::ClearSelection();
						 for ( auto id : copiedID)
						 ed::SelectNode(id, true); //Better UI gestion
					 }
					 );
//			 m_selectedNodes = copiedID;
			m_copiedNodes = copiedID; // To always shift new copy if multiple past is done
		}
	}


    void draw(FlowView * fw) override {

        ed::Begin("Node editor", ImVec2(0, 0));
		testKeys(fw);

		if(fw->getContext()->internalData().get_or_create<GuiLocation>()->applySavedLocationIfFirstTime(reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())))
			fw->getContext()->internalData().get_or_create<GuiLocation>()->d_viewLocation.setValue(reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect());


		for (auto it=fw->getContext()->getData().cbegin();it!=fw->getContext()->getData().cend();it++) {
			DataNodeGui * gui = (*it)->internalData().get<BaseNodeGui,DataNodeGui>();

            if (! gui) {
                gui = new DataNodeGui(*it);
                (*it)->internalData().set<BaseNodeGui>(gui);
            }

            gui->draw(fw);
        }

        for (auto it=fw->getContext()->getTasks().cbegin();it!=fw->getContext()->getTasks().cend();it++) {
			NodeTaskGui * gui = (*it)->internalData().get<BaseNodeGui,NodeTaskGui>();

            if (! gui) {
                gui = new NodeTaskGui(*it);
                (*it)->internalData().set<BaseNodeGui>(gui);
            }

            gui->draw(fw);
        }

        for (auto it=fw->getContext()->getTasks().cbegin();it!=fw->getContext()->getTasks().cend();it++) {
			NodeTaskGui * gui = (*it)->internalData().get<BaseNodeGui,NodeTaskGui>();
            if (gui) gui->draw_links(fw);
        }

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
        flow::helper::XmlLoader::saveView(filename + ".view", fw->getContext());
    }

    void load(const std::string & filename, FlowView * fw) override {
		//The view file is always loaded by the xml file loader to have it loaded even if loaded through ros2_main
    }

private:
    GuiPinData * m_startLinkPin;
    GuiPinData * m_endLinkPin;
    std::vector<ed::NodeId> m_copiedNodes;

    char buffer[128];

};

}
