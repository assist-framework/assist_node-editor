#pragma once

#include <string>
#include <vector>
#include <map>
#include <algorithm>

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/XmlLoader.h>
#include <assist/core/visual/drawing/BaseNodeGui.h>
#include <assist/core/visual/drawing/NodeTaskGui.h>
#include <assist/core/visual/drawing/DataNodeGui.h>
#include <assist/core/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/visual/BaseImWindow.h>
#include <assist/core/visual/custom_gui/CustomGUI/Utils.h>
#include <assist/core/visual/node-editor.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/visual/SelectionInsight.h>


inline std::istream& operator>>(std::istream& in ,ImRect& cam) {
    double mx,my,Mx,My;
    in >> mx;
    in >> my;
    in >> Mx;
    in >> My;
    cam = ImRect(mx,my,Mx,My);
    return in;
}

inline std::ostream& operator<<(std::ostream& out ,const ImRect& cam) {
    return out<<cam.Min.x<<" "<<cam.Min.y<<" "<<cam.Max.x<<" "<<cam.Max.y;
}

inline std::istream& operator>>(std::istream& in ,ImColor& c) {
    float r,g,b,a;
    in >> r;
    in >> g;
    in >> b;
    in >> a;
    c = ImColor(r,g,b,a);
    return in;
}

inline std::ostream& operator<<(std::ostream& out ,const ImColor& c) {
    return out<<c.Value.x<<" "<<c.Value.y<<" "<<c.Value.z<<" "<<c.Value.w;
}

namespace assist::visual {

class NodeView : public BaseCustomGUI {
public:

    Params<float> p_alpha;
    Params<ImColor> p_task_color;
    Params<ImColor> p_data_color;
    Params <ImRect> d_viewLocation;
    Params <float> p_resizePadding;
    Params <float> p_nodeRounding;
    Params <float> p_borderWidth;

    Params <float> p_selectionWidth;

    NodeView()
    : p_alpha(initParams(&p_alpha,0.95f, "alpha","alpha style"))
    , p_task_color(initParams(&p_task_color,ImColor(40, 40, 40), "task_color","Task color"))
    , p_data_color(initParams(&p_data_color,ImColor(100, 20, 20), "data_color","Data color"))
    , d_viewLocation(initParams(&d_viewLocation, "viewLocation", "view location"))
    , p_resizePadding(initParams(&p_resizePadding, 4.0f, "resizePadding", "Resize padding"))
    , p_nodeRounding(initParams(&p_nodeRounding, 12.0f, "nodeRounding", "Resize padding"))
    , p_borderWidth(initParams(&p_borderWidth, 1.5f, "borderWidth", "Resize padding"))
    , p_selectionWidth(initParams(&p_selectionWidth, 200.0f, "selectionWidth", "Resize padding"))
    , m_reset_view_later(0)
    , m_save_view(true) {
        ed::Config config;
        config.SettingsFile = NULL;

        m_Editor = ed::CreateEditor(&config);

        m_startLinkPin = NULL;
        m_endLinkPin = NULL;

        m_showStyleEditor = false;

        //Don't ask me why, but node editor doesn't take NavigateTo command into account the 4 first times
        m_reset_view_later = 5;

		p_nodeRounding.addCallback([this](){
			m_styleEditorChanded = true;
		});
		p_borderWidth.addCallback([this](){
			m_styleEditorChanded = true;
		});


        memset(m_buffer,0,256);
    }

    ~NodeView()
	{
		if (m_Editor)
		{
			ed::DestroyEditor(m_Editor);
			m_Editor = nullptr;
		}
    }

	virtual std::string getName()
	{
		return std::string("NodeView");
	}


    void mouseDoubleClick() {
        if(ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        {
            if(ed::IsNodeSelected(ed::GetHoveredNode()))
            {
                BaseNodeGui * nodegui = ed::GetHoveredNode().AsPointer<BaseNodeGui>();
                core::BaseNode::WPtr obj = nodegui->getNode();
                auto o = obj.lock();
                if (! o) return;
                void * addrpopup = o.get();

                if(core::TaskNode::SPtr taskNode = std::dynamic_pointer_cast<core::TaskNode>(o))
				{
					auto widget_drawInternal = BaseWidgetSplitDrawer::SPtr(new WidgetSplitInternalTasks(taskNode));
					auto widget_drawInfo = BaseWidgetSplitDrawer::SPtr(new WidgetSplitInfos(&(taskNode->getInternalStream())));

                    m_popup[addrpopup] = [this,obj,addrpopup,widget_drawInternal,widget_drawInfo]()
					{
                        auto o = obj.lock();
                        if (! o) {
                            m_popup.erase(addrpopup);
                            return;
                        }

                        bool draw = true;
                        if (ImGui::Begin(o->getName().c_str(), &draw))
                        {
                            ImGui::BeginTabBar(o->getName().c_str());
                            if (ImGui::BeginTabItem("Prametrize"))
                            {
                                visual::parametrize(o);
                                ImGui::EndTabItem();
                            }
                            if (ImGui::BeginTabItem("InternalTasks"))
                            {
                                widget_drawInternal->draw(ImGui::GetContentRegionAvail().x,ImGui::GetContentRegionAvail().y);
                                ImGui::EndTabItem();
                            }
                            if (ImGui::BeginTabItem("Infos"))
                            {
                                widget_drawInfo->draw(ImGui::GetContentRegionAvail().x,ImGui::GetContentRegionAvail().y);
                                ImGui::EndTabItem();
                            }
                            ImGui::EndTabBar();
                        }
                        ImGui::End();

                        if (!draw) {
                            m_popup.erase(addrpopup);
                        }
					};


                } else {
                    m_popup[addrpopup] = [this,addrpopup,obj](){
                        auto o = obj.lock();
                        if (! o) {
                            m_popup.erase(addrpopup);
                            return;
                        }

                        bool draw = true;
                        if (ImGui::Begin(o->getName().c_str(), &draw))
                        {
                            visual::parametrize(o);
                        }

                        ImGui::End();

                        if (!draw) {
                            m_popup.erase(addrpopup);
                        }
                    };
				}



            }
        }
    }


	void testKeys()
	{
		//Ctrl+D
		if(BaseImWindow::testCtrl_plus_Key(ImGuiKey_D))
		{


            std::unordered_map<core::TaskNode*,core::TaskNode::SPtr> taskParentChildMap;
            std::unordered_map<core::BaseDataNode*,core::BaseDataNode::SPtr> dataParentChildMap;

            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);


			//Node creation
            for(auto node: selectedNodes) {
                BaseNodeGui * nodegui = node.AsPointer<BaseNodeGui>();
                if (!nodegui) continue;

                auto n = nodegui->getNode().lock();
                if (!n) continue;


                core::BaseObjectDescription currObject;
                currObject.className = n->getClassName();
                currObject.templateName = n->getTemplateName();
                for(auto param : n->getParams()) {
                    if (param->getName()!=std::string("name"))
                        currObject.setAttribute(param->getName(),param->getValueString());
                }

                core::TaskNode::SPtr copiedTaskNode;
                core::BaseDataNode::SPtr copiedDataNode;
                if ((copiedTaskNode = std::dynamic_pointer_cast<core::TaskNode>(n))) {
                    core::TaskNode::SPtr newTask = core::Context::getRootContext()->createTask(&currObject).lock();
                    if (newTask)
                        taskParentChildMap[copiedTaskNode.get()] = newTask;

                } else if ((copiedDataNode = std::dynamic_pointer_cast<core::BaseDataNode>(n))) {
                    core::BaseDataNode::SPtr newData = core::Context::getRootContext()->createData(&currObject).lock();
                    if (newData)
                        dataParentChildMap[copiedDataNode.get()] = newData;
                }
			}

			//link creation
            for(std::pair<const core::TaskNode*,core::TaskNode::SPtr> currPC : taskParentChildMap)
			{
				for(auto & link : currPC.first->getInputLinks())
				{
					core::BaseDataNode* linkedData = dynamic_cast<core::BaseDataNode*>(link->getLinked());
					if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
                        currPC.second->getInputLink(link->getName()).lock()->connect(dataParentChildMap[linkedData].get());

					core::BaseDataLinkInOut* linkedInout = dynamic_cast<core::BaseDataLinkInOut*>(link->getLinked());
					if(! linkedInout) continue;
					core::TaskNode* tn = dynamic_cast<core::TaskNode*>(linkedInout->getOwner());
					if (! tn) continue;

					if (taskParentChildMap.find(tn) != taskParentChildMap.end())
                        currPC.second->getInputLink(link->getName()).lock()->connect(taskParentChildMap[tn]->getInOutputLink(linkedInout->getName()).lock().get());

				}
				for(auto & link : currPC.first->getOutputLinks())
				{
					core::BaseDataNode* linkedData = dynamic_cast<core::BaseDataNode*>(link->getLinked());
					if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
                        currPC.second->getOutputLink(link->getName()).lock()->connect(dataParentChildMap[linkedData].get());
				}

				for(auto & link : currPC.first->getInOutputLinks())
				{
					core::BaseDataNode* linkedData = dynamic_cast<core::BaseDataNode*>(link->getLinked());
					if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
					{
                        currPC.second->getInOutputLink(link->getName()).lock()->connect(dataParentChildMap[linkedData].get());
						continue;
					}

					core::BaseDataLinkInOut* linkedInout = dynamic_cast<core::BaseDataLinkInOut*>(link->getLinked());
					if(! linkedInout) continue;
					core::TaskNode* tn = dynamic_cast<core::TaskNode*>(link->getOwner());
					if (! tn) continue;

					if(taskParentChildMap.find(tn) != taskParentChildMap.end()) {
                        currPC.second->getInOutputLink(link->getName()).lock()->connect(taskParentChildMap[tn]->getInOutputLink(linkedInout->getName()).lock().get());
					}
				}

//            for(auto & link : currPC.first->getSignal())
//			{
//                const std::set<core::BaseDataContainer*> linkedData = link->getLinked();
//				for(auto linkedSignal : linkedData)
//				{
//                    std::cerr << "I DON'T KNOW HOW TO DUPLICATE SIGNALS .... PAUL ??? " << std::endl;
//					auto destOwner = taskParentChildMap.find(dynamic_cast<core::TaskNode*>(linkedSignal->getOwner()));
//					if( destOwner != taskParentChildMap.end())
//						core::utils::getObjectFromName(link->getName(),currPC.second->getSignaIn())->connect(core::utils::getObjectFromName(linkedSignal->getName(),destOwner->second->getSignalOut()));

//				}

//			}
			}

//			nodesDuplicated(taskParentChildMap,dataParentChildMap);

//			core::helper::Scheduler::executeLater([this,taskParentChildMap,dataParentChildMap]() //Let Node editor draw them once before selecting them
//              {
//                  auto & selectedNodes = m_selectionPane.getSelectedNodes();
//                  //Select newly created nodes
//                  for(auto node : taskParentChildMap)
//                  {
//                      selectedNodes[dynamic_cast<core::BaseNode*>(node.first)] = false;
//                      selectedNodes[dynamic_cast<core::BaseNode*>(node.second)] = true;
//                  }
//                  for(auto node : dataParentChildMap)
//                  {
//                      selectedNodes[dynamic_cast<core::BaseNode*>(node.first)] = false;
//                      selectedNodes[dynamic_cast<core::BaseNode*>(node.second)] = true;
//                  }
//              });
        }
    }



	void mouseClickPorts() {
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
                        std::string error_msg("x Incompatible Pin Type :\n");
                        error_msg+=core::helper::NameDecoder::decodeFullName(startPin->getTypeInfo()) + std::string(":") + std::to_string(startPin->type()) + std::string("\n");
                        error_msg+=core::helper::NameDecoder::decodeFullName(endPin->getTypeInfo()) + std::string(":") + std::to_string(endPin->type()) + std::string("\n");
                        showLabel(error_msg.c_str(), ImColor(45, 32, 32, 180));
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

    void showTaskInsights()
    {
        static std::chrono::system_clock::time_point s_beginHoover;

        GuiPinData * pin = ed::GetHoveredPin().AsPointer<GuiPinData>();

        if(pin == NULL) {
            s_beginHoover = std::chrono::system_clock::now();
            return;
        }

        if (pin->type()) return;

        if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - s_beginHoover).count() > 500)
        {
            core::BaseDataContainer::SPtr data = pin->getOwner()->getData().lock();
            if (! data) return;

//            core::BaseLink * baseLink;
//            DataLinkInput *linkIn;
//            SignalPinGui *signalIn;
//            if ((linkIn = dynamic_cast<DataLinkInput *>(pin->getOwner()))) {
//                baseLink = dynamic_cast<core::BaseLink*>(linkIn->m_link);
//            } else if ((signalIn = dynamic_cast<SignalPinGui *>(pin->getOwner()))) {
//                baseLink = dynamic_cast<core::Signal*>(signalIn->getOwner());
//            } else {
//                return;
//            }
//            core::TaskNode *taskNode = dynamic_cast<core::TaskNode *>(baseLink->getOwner());

//            if (taskNode)
//            {
                ImVec2 initCursor = ImGui::GetCursorPos();
                ImGui::SetCursorPos(ImGui::GetMousePos());
                ImVec2 currCursor = ImGui::GetCursorPos();
//                const auto * tasks = taskNode->getRegisteredTask(baseLink);
                std::stringstream msg;

//                if(tasks)
//                {
                    msg << "Callback on :" << std::endl;
                    std::cout << "DRAW TASK SIZE = " << data->getTasks().size() << std::endl;
                    for (auto execmap: data->getTasks())
                    {
                        msg << "*" << core::helper::NameDecoder::decodeClassName(execmap.first.type) << std::endl;
                        for (auto link: execmap.second) {
                            for (auto task: link.second) {
                                msg << "--" << link.first->getName() << "=>" << task->getName() << std::endl;
                            }
                        }

                    }
//                }
//                else
//                {
//                    msg <<"No callback"<<std::endl;
//                }
                ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
                float padding = ImGui::GetTextLineHeight() ;


                ImGui::GetWindowDrawList()->AddRectFilled(currCursor + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), currCursor + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                                          ImColor(102, 126, 153), padding*0.2);
                ImGui::GetWindowDrawList()->AddText(currCursor+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );
////                ImGui::TextUnformatted(msg.str().c_str());

                ImGui::SetCursorPos(initCursor);
//            }

        }
    }

    void menuDelete() {
        if (ed::BeginDelete())
        {
            ed::LinkId linkId = 0;

            while (ed::QueryDeletedLink(&linkId)) {
				if (ed::AcceptDeletedItem()) {
					LinkGui * data = linkId.AsPointer<LinkGui>();
//					DataLinkGui * data = reinterpret_cast<DataLinkGui*>(linkId.AsPointer<LinkGui>());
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
					{
                        core::BaseNode::WPtr delNode = node_gui->getNode();

                        core::helper::Scheduler::executeLater([delNode](){
                            auto n = delNode.lock();
                            if (!n) return;

                            core::Context::getRootContext()->delObject(n);
                        });
					}
                }
            }
        }
        ed::EndDelete();
    }

//    std::map<std::string,std::map<std::string,std::map<std::string,assist::core::ClassEntry> > > getFactoryMap(const std::string & /*buffer*/) {
////		std::string filter = toLower(buffer);

//        auto & entries = core::ObjectFactory::getInstance()->getEntries();
//        std::map<std::string,std::map<std::string,std::map<std::string,assist::core::ClassEntry> > > mapfactory;

//        for (auto it=entries.cbegin();it!=entries.cend();it++) {
//            for (auto it2=it->second.cbegin();it2!=it->second.cend();it2++) {
//                const core::ClassEntry & entry = it2->second;

////				if (! filter.empty()) {
////					std::string lowerclass = toLower(entry._classname);
////					if (lowerclass.find(filter) == std::string::npos) continue;
////				}

////				if((entry._classname == std::string("DataNode"))&&(entry._templateName.size()>6))
////				{
////					if(entry._templateName.substr(0,6)==std::string("ros2::"))
////					{
////						mapfactory[entry._templateName.substr(0,entry._templateName.find("::",7))][entry._classname][entry._templateName] = entry;
////						continue;
////					}
////				}

//                mapfactory[entry._namespace][entry._classname][entry._templateName] = entry;

//            }
//        }
//        return mapfactory;
//    }

    void contextMenu() {


        bool open = false;
        ed::Suspend();

        if (ed::ShowBackgroundContextMenu()) {
            open = true;
            ImGui::OpenPopup("Create New Node");
        }

        ed::Resume();

        if(open)
            openPopupPosition = ImGui::GetMousePos();


        ed::Suspend();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));

        if (ImGui::BeginPopup("Create New Node")) {

            ImGui::InputText("##edit", m_buffer, 256);
            auto filter = to_lower(m_buffer);

            core::BaseObjectDescription arg_data;
            if (draw_menu_tree("Data", NamespaceMapEntries::parse(core::factory::DataFactory::getEntries()), arg_data, filter.c_str())) {
                core::BaseDataNode::WPtr dataNode = core::Context::getRootContext()->createData(&arg_data);
                auto n = dataNode.lock();
                if (n) {
                    DataNodeGui* gui = new DataNodeGui(dataNode);
                    gui->setPosition(openPopupPosition.x,openPopupPosition.y);
                    n->internalData().set<BaseNodeGui>(gui);
                }
            }

            core::BaseObjectDescription arg_task;
            if (draw_menu_tree("Task", NamespaceMapEntries::parse(core::factory::TaskFactory::getEntries()), arg_task, filter.c_str())) {
                core::TaskNode::WPtr taskNode = core::Context::getRootContext()->createTask(&arg_task);
                auto t = taskNode.lock();
                if (t) {
                    NodeTaskGui* gui = new NodeTaskGui(taskNode);
                    gui->setPosition(openPopupPosition.x,openPopupPosition.y);
                    t->internalData().set<BaseNodeGui>(gui);
                }
            }


            ImGui::EndPopup();
        } else memset(m_buffer,0,256);

        ImGui::PopStyleVar();

        ed::Resume();

    }

//    virtual void newObjectCreated(core::BaseNode* node)
//	{
//		ImRect viewRect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
//		core::TaskNode* taskNode;
//		core::BaseDataNode* dataNode;
//		if ((taskNode = dynamic_cast<core::TaskNode*>(node))) //If it's a task
//		{
//			NodeTaskGui* gui = new NodeTaskGui(taskNode);
//			gui->setPosition(viewRect.GetCenter());
//			taskNode->internalData().set<BaseNodeGui>(gui);
//		}
//		else if ((dataNode = dynamic_cast<core::BaseDataNode*>(node)))
//		{
//			DataNodeGui* gui = new DataNodeGui(dataNode);
//			gui->setPosition(viewRect.GetCenter());
//			dataNode->internalData().set<BaseNodeGui>(gui);
//		}

//	}

//    virtual void nodesDuplicated(std::unordered_map<core::TaskNode*,core::TaskNode*> taskParentChildMap,
//                                 std::unordered_map<core::BaseDataNode*,core::BaseDataNode*> dataParentChildMap) override
//    {
//        auto & copiedNodes = m_selectionPane.getSelectedNodes();

//		ImVec2 topLeft(std::numeric_limits<float>::max(),std::numeric_limits<float>::max());
//		ImVec2 bottomRight(-std::numeric_limits<float>::max(),-std::numeric_limits<float>::max());
//		for(auto node : copiedNodes)
//		{
//            if(!node.second) continue;

//			BaseNodeGui* nodeGui = node.first->internalData().get<BaseNodeGui>();
//			ImVec2 NodePose = ImVec2(nodeGui->getPosition().x(),nodeGui->getPosition().y());
//			ImVec2 NodeSize = ed::GetNodeSize(nodeGui->getId());
//			if(nodeGui)
//			{
//				if(NodePose.x<topLeft.x)
//					topLeft.x = NodePose.x;
//				if(NodePose.y<topLeft.y)
//					topLeft.y = NodePose.y;

//				if((NodePose+NodeSize).x>bottomRight.x)
//					bottomRight.x = (NodePose+NodeSize).x;
//				if((NodePose+NodeSize).y>bottomRight.y)
//					bottomRight.y = (NodePose+NodeSize).y;
//			}

//		}


//		ImVec2 copiedTopLeft = ImVec2(bottomRight.x,topLeft.y /*+ 0.2*(bottomRight.y-topLeft.y)*/);

//		//Node creation
//		for(auto node : taskParentChildMap)
//		{
//            node.second->internalData().set<BaseNodeGui>(new NodeTaskGui(node.second));
//            node.second->internalData().get<BaseNodeGui>()->setPosition(ImVec2(node.first->internalData().get<BaseNodeGui>()->getPosition().x(),node.first->internalData().get<BaseNodeGui>()->getPosition().y())-topLeft + copiedTopLeft);
//        }
//		for(auto node : dataParentChildMap)
//		{
//            node.second->internalData().set<BaseNodeGui>(new DataNodeGui(node.second));
//            node.second->internalData().get<BaseNodeGui>()->setPosition(ImVec2(node.first->internalData().get<BaseNodeGui>()->getPosition().x(),node.first->internalData().get<BaseNodeGui>()->getPosition().y())-topLeft + copiedTopLeft);
//        }

//    }

    void ShowStyleEditor() {
		auto& editorStyle = ed::GetStyle();
		if(m_styleEditorChanded)
		{
			editorStyle.NodeBorderWidth = p_borderWidth.getValue();
			editorStyle.NodeRounding = p_nodeRounding.getValue();
			m_styleEditorChanded = false;
		}

		if (!m_showStyleEditor) return;

        if (!ImGui::Begin("Style", &m_showStyleEditor))
        {
            ImGui::End();
            return;
        }

        ImGui::TextUnformatted("Values");

        if (ImGui::Button("Reset to defaults"))
            editorStyle = ed::Style();

        ImGui::Spacing();

        if (ImGui::DragFloat("Alpha", &p_alpha.beginEdit(), 0.01f, 0.0f, 1.0f))
            p_alpha.endEdit();

        if (ImGui::ColorEdit4("Task Color", &p_task_color.beginEdit().Value.x))
            p_task_color.endEdit();

        if (ImGui::ColorEdit4("Data Color", &p_data_color.beginEdit().Value.x))
            p_data_color.endEdit();

        if (ImGui::DragFloat("Resize Padding", &p_resizePadding.beginEdit(), 0.1f, 0.0f, 40.0f))
            p_resizePadding.endEdit();

        if (ImGui::DragFloat("Node Rounding", &p_nodeRounding.beginEdit(), 0.1f, 0.0f, 40.0f))
			p_nodeRounding.endEdit();

        if (ImGui::DragFloat("Border Width", &p_borderWidth.beginEdit(), 0.02f, 0.0f, 15.0f))
			p_borderWidth.endEdit();

//        ImGui::DragFloat4("Node Padding", &editorStyle.NodePadding.x, 0.1f, 0.0f, 40.0f);
        ImGui::DragFloat("Hovered Node Border Width", &editorStyle.HoveredNodeBorderWidth, 0.1f, 0.0f, 15.0f);
        ImGui::DragFloat("Selected Node Border Width", &editorStyle.SelectedNodeBorderWidth, 0.1f, 0.0f, 15.0f);
        ImGui::DragFloat("Pin Rounding", &editorStyle.PinRounding, 0.1f, 0.0f, 40.0f);
        ImGui::DragFloat("Pin Border Width", &editorStyle.PinBorderWidth, 0.1f, 0.0f, 15.0f);
        ImGui::DragFloat("Link Strength", &editorStyle.LinkStrength, 1.0f, 0.0f, 500.0f);
        //ImVec2  SourceDirection;
        //ImVec2  TargetDirection;
        ImGui::DragFloat("Scroll Duration", &editorStyle.ScrollDuration, 0.001f, 0.0f, 2.0f);
        ImGui::DragFloat("Flow Marker Distance", &editorStyle.FlowMarkerDistance, 1.0f, 1.0f, 200.0f);
        ImGui::DragFloat("Flow Speed", &editorStyle.FlowSpeed, 1.0f, 1.0f, 2000.0f);
        ImGui::DragFloat("Flow Duration", &editorStyle.FlowDuration, 0.001f, 0.0f, 5.0f);
        //ImVec2  PivotAlignment;
        //ImVec2  PivotSize;
        //ImVec2  PivotScale;
        //float   PinCorners;
        //float   PinRadius;
        //float   PinArrowSize;
        //float   PinArrowWidth;
        ImGui::DragFloat("Group Rounding", &editorStyle.GroupRounding, 0.1f, 0.0f, 40.0f);
        ImGui::DragFloat("Group Border Width", &editorStyle.GroupBorderWidth, 0.1f, 0.0f, 15.0f);

        ImGui::Separator();

//        static ImGuiTextFilter filter;
//        filter.Draw("", 0);

        ImGui::Spacing();

        ImGui::PushItemWidth(-160);
        for (int i = 0; i < ed::StyleColor_Count; ++i)
        {
            auto name = ed::GetStyleColorName((ed::StyleColor)i);
//            if (!filter.PassFilter(name))
//                continue;

            ImGui::ColorEdit4(name, &editorStyle.Colors[i].x);
        }
        ImGui::PopItemWidth();

        ImGui::End();
    }

    void showPopup() {
        std::map<void*,std::function<void()> > popup = m_popup;
        for (auto it=popup.cbegin();it!=popup.cend();it++) {
            it->second();
        }
    }

    const ImRect& getClipRect() {
        return reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
    }

    inline void ShowMenu() {
        if(ImGui::Button("Hide")) {
            p_selectionWidth.setValue(MINIMUM_SPLITTER_WIDTH);
        }

        ImGui::SameLine();
        if(ImGui::Button("Edit Style")) {
            m_showStyleEditor = true;
        }

        if(ImGui::Button("Fit View")) {
            ed::NavigateToContent();
        }

        ImGui::SameLine();
        if(ImGui::Button("Reload view")) {
            m_reset_view_later = 1;
        }

//        ImGui::SameLine();
        ImGui::Checkbox("Save view",&m_save_view);


//        ImGui::SameLine();
    }

//    inline void ShowSelection() {
//        //Gather the selected nodes from flow view
//        auto & selectedNodes = m_selectionPane.getSelectedNodes();
//        for(auto data : core::Context::getRootContext()->getDatas())
//        {
//            BaseNodeGui* nodeGui = data->internalData().get<BaseNodeGui>();
//            if(!nodeGui)
//                continue;
//            if(selectedNodes[data] )
//            {
//                if(!ed::IsNodeSelected( nodeGui->getId() )) ed::SelectNode(nodeGui->getId(),true); //If you select the object every time, a segfault happends when deleting the node.
//            }
//            else
//                ed::DeselectNode(nodeGui->getId());
//        }
//        for(auto task : core::Context::getRootContext()->getTasks())
//        {
//            BaseNodeGui* nodeGui = task->internalData().get<BaseNodeGui>();
//            if(!nodeGui)
//                continue;
//            if(selectedNodes[task])
//            {
//                if(!ed::IsNodeSelected( nodeGui->getId() )) ed::SelectNode(nodeGui->getId(),true);
//            }
//            else
//                ed::DeselectNode(nodeGui->getId());
//        }
//    }


    inline void showWidgets() {
//        ImVec2 posNow = ImGui::GetCursorPos();

//        ImGui::BeginChild("WidgetChild");

        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            DataNodeGui * gui = (*it)->internalData().get<BaseNodeGui,DataNodeGui>();

            if (! gui) continue;

            gui->renderWidget();
        }
//        ImGui::EndChild();
//        ImGui::SetCursorPos(posNow);
    }

    inline void showNodes() {
        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            DataNodeGui * gui = (*it)->internalData().get<BaseNodeGui,DataNodeGui>();

            if (! gui) {
                gui = new DataNodeGui(*it);
                (*it)->internalData().set<BaseNodeGui>(gui);
            }

            gui->draw(this);
        }

        for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
            NodeTaskGui * gui = (*it)->internalData().get<BaseNodeGui,NodeTaskGui>();

            if (! gui) {
                gui = new NodeTaskGui(*it);
                (*it)->internalData().set<BaseNodeGui>(gui);
            }

            gui->draw(this);
        }

        for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
            NodeTaskGui * gui = (*it)->internalData().get<BaseNodeGui,NodeTaskGui>();
            if (gui) gui->draw_links(this);
        }
    }



    void draw() override {
        core::helper::AdvancedTimer::stepBegin("Node view");

        ImGui::BeginChild("NodeView");

        ed::SetCurrentEditor(m_Editor);

        m_rightPaneWidth = ImGui::GetWindowWidth()-100-p_selectionWidth.getValue();
        Splitter("##Splitter", true, 4.0f, &(p_selectionWidth.beginEdit()), &m_rightPaneWidth, MINIMUM_SPLITTER_WIDTH, MINIMUM_SPLITTER_WIDTH);

        ImGui::BeginChild("Selection", ImVec2(p_selectionWidth.getValue(), 0), false);
        if (p_selectionWidth.getValue()>MINIMUM_SPLITTER_WIDTH) {
            ShowMenu();
            ShowStyleEditor();
            m_selectionPane.draw();
        }
        ImGui::EndChild();
        ImGui::SameLine();

        ImGui::BeginChild("NodeView",ImVec2(0,0),false,ImGuiWindowFlags_NoScrollbar);

        handleViewResetPosition();
        showPopup();

        auto posNow = ImGui::GetCursorPos();

        showWidgets();

//        ImGui::Text("Node View");
        ImGui::Text("%f %f %f %f", d_viewLocation.getValue().Min.x,
                                   d_viewLocation.getValue().Min.y,
                                   d_viewLocation.getValue().Max.x,
                                   d_viewLocation.getValue().Max.y);
        ImGui::SetCursorPos(posNow);

        ed::Begin("Node editor");
			testKeys();
            showNodes();
            contextMenu();
            mouseClickPorts();
            mouseDoubleClick();
            menuDelete();
        ed::End();

        showTaskInsights();
        processActions();
//        processSelection();

        ImGui::EndChild();

        ImGui::EndChild();

		core::helper::AdvancedTimer::stepEnd("Node view");
    }

    void handleViewResetPosition() {
        if (m_reset_view_later == 0 && m_save_view) {
            d_viewLocation.setValue(getClipRect());
        }

        if (m_reset_view_later==1)
            reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->NavigateTo(d_viewLocation.getValue(), true, 0.0f);

        if (m_reset_view_later>0)
            m_reset_view_later--;
    }

//    void processSelection() {
//        auto & selectedNodes = m_selectionPane.getSelectedNodes();
//        //Report the selected nodes to Flow view
//        for(auto data : core::Context::getRootContext()->getDatas())
//        {
//            BaseNodeGui* nodeGui = data->internalData().get<BaseNodeGui>();
//            if(nodeGui)
//                selectedNodes[data] = ed::IsNodeSelected(nodeGui->getId());
//        }
//        for(auto task : core::Context::getRootContext()->getTasks())
//        {
//            BaseNodeGui* nodeGui = task->internalData().get<BaseNodeGui>();
//            if(nodeGui)
//                selectedNodes[task] = ed::IsNodeSelected(nodeGui->getId());
//        }
//    }

    void processActions() {
        auto action = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(m_Editor)->GetCurrentAction();
        if (action == NULL) return;

        if (ax::NodeEditor::Detail::DragAction * a = action->AsDrag()) {
            for (unsigned i=0;i<a->m_Objects.size();i++) {
                auto obj = a->m_Objects[i]->ID().AsPointer<BaseNodeGui>();
                obj->dragAction(this);
            }
        } else if (ax::NodeEditor::Detail::SizeAction * a = action->AsSize()) {
            auto obj = a->m_SizedNode->ID().AsPointer<BaseNodeGui>();
            obj->resizeAction(this);
        }
    }

    ax::NodeEditor::EditorContext * getEditor() { return m_Editor; }



private:
    GuiPinData * m_startLinkPin;
    GuiPinData * m_endLinkPin;

    ax::NodeEditor::EditorContext* m_Editor;

    bool m_showStyleEditor;
    bool m_styleEditorChanded;

    std::map<void* ,std::function<void()> > m_popup;

    unsigned m_reset_view_later;

    bool m_save_view;

    float m_rightPaneWidth;

    SelectionInsight m_selectionPane;

    ImVec2 openPopupPosition;
    char m_buffer[256];
};

}
