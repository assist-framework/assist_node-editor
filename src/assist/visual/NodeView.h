#pragma once

#include <string>
#include <vector>
#include <map>

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/helper/XmlLoader.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>

#include <assist/visual/window/ImguiWindow.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/Utils.h>
#include <assist/visual/node-editor.h>
#include <assist/core/ObjectFactory.h>
#include <assist/visual/SelectionInsight.h>
#include <assist/visual/NodeLayout.h>
#include <assist/visual/NodeInsight.h>
#include <assist/visual/StyleEditor.h>
#include <assist/visual/ContextSelection.h>
#include <assist/visual/ParamEditor.h>
#include <assist/visual/custom_gui/CustomGUI/NamespaceMapEntries.h>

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

namespace assist::visual {

class NodeView : public BaseCustomGUI {
public:

    Params<Vec4f> p_task_color;
    Params<Vec4f> p_data_color;
    Params<Vec4f> p_group_color;
    Params <ImRect> d_viewLocation;
    Params <float> p_resizePadding;
    Params <float> p_nodeRounding;
    Params <float> p_borderWidth;
    Params <float> p_selectionWidth;

    NodeView()
    : p_task_color(initParams(&p_task_color,Vec4f(0.15,0.15,0.15, 0.9), "task_color","Task color"))
    , p_data_color(initParams(&p_data_color,Vec4f(0.4, 0.08, 0.08, 0.9), "data_color","Data color"))
    , p_group_color(initParams(&p_group_color,Vec4f(0.18, 0.4, 0.08, 0.9), "group_color","Data color"))
    , d_viewLocation(initParams(&d_viewLocation, "viewLocation", "view location"))
    , p_resizePadding(initParams(&p_resizePadding, 4.0f, "resizePadding", "Resize padding"))
    , p_nodeRounding(initParams(&p_nodeRounding, 12.0f, "nodeRounding", "Resize padding"))
    , p_borderWidth(initParams(&p_borderWidth, 1.5f, "borderWidth", "Resize padding"))
    , p_selectionWidth(initParams(&p_selectionWidth, 3.0f, "selectionWidth", "Resize padding"))
    , m_reset_view_later(0)
    , m_save_view(true)
    , m_menuWidth(200.0)
    , m_selectionPane(this)
    , m_contextSelection(this)
    , m_nodeLayout(this)
    , m_styleEditor(this)
    , m_node_insight(this)
    , m_param_editor(this)
    , m_show_data_links(true)
    , m_show_signals(true)
    , m_show_tasks(true)
    {
        ed::Config config;
        config.SettingsFile = NULL;

        m_Editor = ed::CreateEditor(&config);

        m_startLinkPin = NULL;
        m_endLinkPin = NULL;

        //Don't ask me why, but node editor doesn't take NavigateTo command into account the 4 first times
        m_reset_view_later = 5;

        memset(m_buffer,0,256);

        ed::SetCurrentEditor(m_Editor);
        auto& editorStyle = ed::GetStyle();
        editorStyle.Colors[ed::StyleColor_NodeBg] = ImVec4(0,0,0,0);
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

    void testKeys() {
		//Ctrl+D
        if(testCtrl_plus_Key(ImGuiKey_D)) {
            std::unordered_map<core::TaskNode*,core::TaskNode::SPtr> taskParentChildMap;
            std::unordered_map<core::BaseDataNode*,core::BaseDataNode::SPtr> dataParentChildMap;

            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);


			//Node creation
            for(auto node: selectedNodes) {
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                auto n = nodegui->getNode().lock();
                if (!n) continue;

                core::BaseObjectDescription currObject;
                currObject.className = n->getClassName();
                currObject.templateName = n->getTemplateName();

                core::BaseNode::SPtr newNode = core::Context::getRootContext()->createNode(&currObject);

                if (core::TaskNode::SPtr newTask = std::dynamic_pointer_cast<core::TaskNode>(newNode)) {
                    taskParentChildMap[newTask.get()] = newTask;

                    //copy params
                    for(auto param : n->getParams()) {
                        if (param->getName()!=std::string("name"))
                            newTask->setAttribute(param->getName(),param->getValueString());
                    }

                    NodeTaskGui::SPtr internalData = newTask->internalData().get_or_create<BaseNodeGui,NodeTaskGui>(newTask);
                    internalData->setPosition(getContextId(),nodegui->getPosition(getContextId()) + Vec2d(50,0));

                    core::Context::getRootContext()->addNode(newNode);
                } else if (core::BaseDataNode::SPtr newData = std::dynamic_pointer_cast<core::BaseDataNode>(newNode)) {
                    dataParentChildMap[newData.get()] = newData;

                    //copy params
                    for(auto param : n->getParams()) {
                        if (param->getName()!=std::string("name"))
                            newData->setAttribute(param->getName(),param->getValueString());
                    }

                    DataNodeGui::SPtr internalData = newData->internalData().get_or_create<BaseNodeGui,DataNodeGui>(newData);
                    internalData->setPosition(getContextId(),nodegui->getPosition(getContextId()) + Vec2d(50,0));
                    internalData->resize(getContextId(),nodegui->getSize(getContextId())[0],nodegui->getSize(getContextId())[1]);

                    core::Context::getRootContext()->addNode(newNode);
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


        if(testCtrl_plus_Key(ImGuiKey_KeypadAdd)) {
            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);


            //Node selection
            for(auto node: selectedNodes) {
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                auto n = nodegui->getNode().lock();
                if (!n) continue;

                std::vector<ax::NodeEditor::Detail::Link*> local_links;
                reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindLinksForNode(nodegui->getId(),local_links);
                for (unsigned l=0;l<local_links.size();l++) {
                    if (local_links[l]->m_EndPin->m_Node->m_ID == nodegui->getId()) {
                        ed::SelectNode(local_links[l]->m_StartPin->m_Node->m_ID,true);
                    }
                }
            }
        }

        if(testCtrl_plus_Key(ImGuiKey_KeypadSubtract)) {
            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);


            //Node selection
            for(auto node: selectedNodes) {
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                auto n = nodegui->getNode().lock();
                if (!n) continue;

                std::vector<ax::NodeEditor::Detail::Link*> local_links;
                reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindLinksForNode(nodegui->getId(),local_links);
                for (unsigned l=0;l<local_links.size();l++) {
                    if (local_links[l]->m_StartPin->m_Node->m_ID == nodegui->getId()) {
                        ed::SelectNode(local_links[l]->m_EndPin->m_Node->m_ID,true);
                    }
                }
            }
        }

        if(testCtrl_plus_Key(ImGuiKey_KeypadMultiply)) {
            std::vector<ed::NodeId> selectedNodes;
            selectedNodes.resize(ed::GetSelectedObjectCount());
            int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
            selectedNodes.resize(nodeCount);


            //Node selection
            for(auto node: selectedNodes) {
                NodeActionGui * actiongui = node.AsPointer<NodeActionGui>();
                if (!actiongui) continue;
                BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                if (!nodegui) continue;

                auto n = nodegui->getNode().lock();
                if (!n) continue;

                std::vector<ax::NodeEditor::Detail::Link*> local_links;
                reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindLinksForNode(nodegui->getId(),local_links);
                for (unsigned l=0;l<local_links.size();l++) {
                    if (local_links[l]->m_StartPin->m_Node->m_ID == nodegui->getId()) {
                        ed::SelectNode(local_links[l]->m_EndPin->m_Node->m_ID,true);
                    }

                    if (local_links[l]->m_EndPin->m_Node->m_ID == nodegui->getId()) {
                        ed::SelectNode(local_links[l]->m_StartPin->m_Node->m_ID,true);
                    }
                }
            }
        }
    }

    inline void showLabel (const char* label, ImColor color) {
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
    }

	void mouseClickPorts() {
        if (ed::BeginCreate(ImColor(255, 255, 255), 2.0f)) {
            ed::PinId startPinId = 0, endPinId = 0;
            if (ed::QueryNewLink(&startPinId, &endPinId)) {
                GuiPinData * startPin = startPinId.AsPointer<GuiPinData>();
                GuiPinData * endPin   = endPinId.AsPointer<GuiPinData>(); //cast pointer address to basedata

                if (startPin && endPin) {
                    if (startPin!=endPin && (startPin->canConnect(endPin) || endPin->canConnect(startPin))) {
                        showLabel("+ Create Link", ImColor(32, 45, 32, 180));
                        ed::AcceptNewItem(ImColor(128, 255, 128), 4.0f);
                        m_startLinkPin = startPin;
                        m_endLinkPin = endPin;
                    } else {
                        std::string error_msg("x Incompatible Pin Type :\n");

                        if (startPin->type())
                            error_msg+="src:";
                        else
                            error_msg+="dst:";
                        error_msg+=core::helper::NameDecoder::decodeFullName(startPin->getTypeInfo()) + std::string("\n");

                        if (endPin->type())
                            error_msg+="src:";
                        else
                            error_msg+="dst:";
                        error_msg+=core::helper::NameDecoder::decodeFullName(endPin->getTypeInfo()) + std::string("\n");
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
                m_endLinkPin->connect(m_startLinkPin);
            }
            m_startLinkPin = nullptr;
            m_endLinkPin = nullptr;
        }

        ed::EndCreate();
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
                    NodeActionGui * actiongui = nodeId.AsPointer<NodeActionGui>();
                    if (!actiongui) continue;
                    BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
                    if (!nodegui) continue;

                    core::BaseNode::WPtr delNode = nodegui->getNode();

                    core::helper::Scheduler::executeLater([delNode](){
                        auto n = delNode.lock();
                        if (!n) return;

                        core::Context::getRootContext()->delNode(n);
                    });
                }
            }
        }
        ed::EndDelete();
    }

    Vec4f getColor(ed::NodeId gui) {
        if (gui == m_grouping_group) return Vec4f(0,255,0,255);

        NodeActionGui * actiongui = gui.AsPointer<NodeActionGui>();
        if (!actiongui) return Vec4f(0,0,0,255);

        BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
        if (!nodegui) return Vec4f(0,0,0,255);


        if (!nodegui->getTag().empty()) {
            auto it = m_tag_color.find(nodegui->getTag());
            if (it!=m_tag_color.cend()) return it->second;
        }

        if (dynamic_cast<DataNodeGui*>(nodegui)) return p_data_color.getValue();
        else if (dynamic_cast<NodeTaskGui*>(nodegui)) return p_task_color.getValue();
        else if (dynamic_cast<GroupNodeGui*>(nodegui)) return p_group_color.getValue();

        return Vec4f(0,0,0,255);
    }


    void actionContextMenu() {
        bool open = false;
        ed::Suspend();

        if (ed::ShowBackgroundContextMenu()) {
            open = true;
            memset(m_buffer,0,256);
            ImGui::OpenPopup("Create New Node");
        }

        ed::Resume();

        if(open) {
            openPopupPosition = ImGui::GetMousePos();
        }

        ed::Suspend();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));

        if (ImGui::BeginPopup("Create New Node")) {
            ImGui::InputText("##edit", m_buffer, 256);
            auto filter = to_lower(m_buffer);

//            if (ImGui::MenuItem("Group")) {
//                core::Context::getRootContext()->createGroup();
//            }

            core::BaseObjectDescription arg_data;

            for (auto it=core::ObjectFactory::getFactories().cbegin();it!=core::ObjectFactory::getFactories().cend();it++) {
                const core::ObjectFactory * factory = it->second;

                if (draw_menu_tree(factory->getName().c_str(),
                                   NamespaceMapEntries::parse(factory), arg_data, filter.c_str())) {

                    core::BaseNode::SPtr node = core::Context::getRootContext()->createNode(&arg_data);
                    if (node) {
                        auto gui = BaseNodeGui::get_or_create(node);
                        if (gui) gui->setPosition(getContextId(),openPopupPosition.x,openPopupPosition.y);
                        core::Context::getRootContext()->addNode(node);
                    }

//                    if (core::BaseDataNode::SPtr n = std::dynamic_pointer_cast<core::BaseDataNode>(node)) {
//                        DataNodeGui::SPtr gui = DataNodeGui::SPtr(new DataNodeGui(n));
//                        n->internalData().set<BaseNodeGui>(gui);
//                    } else if (core::TaskNode::SPtr t = std::dynamic_pointer_cast<core::TaskNode>(node)) {
//                        NodeTaskGui::SPtr gui = NodeTaskGui::SPtr(new NodeTaskGui(t));
//                        gui->setPosition(getContextId(),openPopupPosition.x,openPopupPosition.y);
//                        t->internalData().set<BaseNodeGui>(gui);
//                        core::Context::getRootContext()->addNode(node);
//                    } else if (core::GroupNode::SPtr g = std::dynamic_pointer_cast<core::GroupNode>(node)) {
//                        GroupNodeGui::SPtr gui = GroupNodeGui::SPtr(new GroupNodeGui(g));
//                        gui->setPosition(getContextId(),openPopupPosition.x,openPopupPosition.y);
//                        t->internalData().set<BaseNodeGui>(gui);
//                        core::Context::getRootContext()->addNode(node);
//                    }
                }
            }

            ImGui::EndPopup();
        }

        ImGui::PopStyleVar();
        ed::Resume();
    }

    void actionDoubleClick(MainWindow * /*mw*/) {
        auto nodeid = ed::GetDoubleClickedNode();

        NodeActionGui * actiongui = nodeid.AsPointer<NodeActionGui>();
        if (!actiongui) return;

        actiongui->doubleClickAction(this);
    }

    void actionNodeMenu(MainWindow * /*mw*/) {
        ed::Suspend();
        if (ed::ShowNodeContextMenu(&m_contextNodeId)) {
            ImGui::OpenPopup("Node Menu");
        }
        ed::Resume();

        NodeActionGui * actiongui = m_contextNodeId.AsPointer<NodeActionGui>();
        if (!actiongui) return;

        ed::Suspend();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));

        actiongui->menuAction(this);

        ImGui::PopStyleVar();
        ed::Resume();
    }

//    void action_group(MainWindow * /*mw*/,GroupNodeGui * groupgui) {
//        ed::Suspend();
//        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));

//        if (ImGui::BeginPopup("Node Menu")) {
//            ImGui::Text("%s",groupgui->getName().c_str());
//            ImGui::Separator();

//            if (groupgui->isExpanded()) {
//                if (ImGui::MenuItem("Group")) groupgui->group();
//            } else {
//                if (ImGui::MenuItem("Expand")) groupgui->expand();
//            }

//            ImGui::EndPopup();
//        }

//        ImGui::PopStyleVar();
//        ed::Resume();
//    }

    void actionPinMenu(MainWindow * mw) {
        ed::Suspend();

        if (ed::ShowPinContextMenu(&m_contextPinId)) {
            ImGui::OpenPopup("Pin Menu");
        }

        ed::Resume();

        GuiPinData * pin_gui = m_contextPinId.AsPointer<GuiPinData>();
        if (pin_gui == NULL) return;

        core::BaseConnectable::SPtr pin = pin_gui->getOwner()->getBaseConnectable(pin_gui->type()).lock();
        if (pin == NULL) return;

        ed::Suspend();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));

        if (ImGui::BeginPopup("Pin Menu")) {
            ImGui::Text("%s",pin->getName().c_str());
            ImGui::Separator();

            auto w = ActionMenuFactory::draw_as_tree(pin);
            if (w) mw->addPopupWidget(w);

            ImGui::EndPopup();
        }

        ImGui::PopStyleVar();
        ed::Resume();
    }

    const ImRect& getClipRect() {
        return reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
    }

    inline void ShowMenu(visual::MainWindow * mw) {
        if(ImGui::Button("Hide")) {
            m_menuWidth = MINIMUM_SPLITTER_WIDTH;
        }

        ImGui::SameLine();
        ImGui::Checkbox("Save view",&m_save_view);


        m_styleEditor.draw(this);ImGui::SameLine();m_nodeLayout.draw(this);
        m_contextSelection.draw(this);ImGui::SameLine(); m_param_editor.draw(this);

        if(ImGui::Button("Fit View")) {
            ed::NavigateToContent();
        }

        ImGui::SameLine();
        if(ImGui::Button("Fit selection")) {
//            m_reset_view_later = 1;
            ed::NavigateToSelection(true);
        }

        ImGui::Checkbox("Show Signals",&m_show_signals);
        ImGui::Checkbox("Show Data",&m_show_data_links);
        ImGui::Checkbox("Show Tasks",&m_show_tasks);

        m_selectionPane.draw(mw,this);
    }

    inline void showWidgets(int tabs_y) {
        const auto & nodes = core::Context::getRootContext()->getNodes();
        for (auto it=nodes.cbegin();it!=nodes.cend();it++) {
            BaseNodeGui::SPtr gui = it->second->internalData().get<BaseNodeGui>();

            if (! gui) continue;
            if (! gui->isInContext(getContextId())) continue;
            if (gui->isGrouped(getContextId())) continue;

            gui->renderWidget(tabs_y,this);
        }
    }

    inline void showNodes() {
//        core::Context::getRootContext()->internalData();

        for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
            auto gui = BaseNodeGui::get_or_create(it->second);
            if (gui==NULL) continue;

            if (gui->isGrouped(getContextId())) continue;
            if (gui->isInContext(getContextId())) gui->draw(this);
        }

//        for (auto it=core::Context::getRootContext()->getGroups().cbegin();it!=core::Context::getRootContext()->getGroups().cend();it++) {
//            auto gui = (*it)->internalData().get_or_create<GroupNodeGui>(*it);
//            if (gui==NULL) continue;

//            if (gui->isInContext(getContextId())) gui->draw(getContextId(),this);
//        }


//        for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
//            BaseNodeGui::SPtr gui = it->second->internalData().get<BaseNodeGui>();
//            if (! gui) continue;

//            if (gui->isGrouped(getContextId())) continue;
//            if (gui->isInContext(getContextId())) gui->draw_links(this);
//        }

//        for (auto it=core::Context::getRootContext()->getGroups().cbegin();it!=core::Context::getRootContext()->getGroups().cend();it++) {
//            auto gui = (*it)->internalData().get_or_create<GroupNodeGui>(*it);
//            if (gui==NULL) continue;

//            if (gui->isInContext(getContextId())) gui->draw_links(getContextId(),this);
//        }
    }

    void draw(MainWindow * mw) override {
        auto timer = core::helper::AdvancedTimer::stepBegin("Node view");

        ImGui::BeginChild("NodeView");

        ed::SetCurrentEditor(m_Editor);

        m_rightPaneWidth = ImGui::GetWindowWidth()-100-m_menuWidth;
        Splitter("##Splitter", true, 4.0f, &m_menuWidth, &m_rightPaneWidth, MINIMUM_SPLITTER_WIDTH, MINIMUM_SPLITTER_WIDTH);

        ImGui::BeginChild("Selection", ImVec2(m_menuWidth, 0), false);
        if (m_menuWidth>MINIMUM_SPLITTER_WIDTH) ShowMenu(mw);

        ImGui::EndChild();


        ImGui::SameLine();

        ImGui::BeginChild("NodeView",ImVec2(0,0),false,ImGuiWindowFlags_NoScrollbar);

        auto posTab = ImGui::GetCursorPos();
        m_contextSelection.showTabs();
        auto posNow = ImGui::GetCursorPos();
        showWidgets(posNow.y - posTab.y);

//        ImGui::Text("Node View");
        ImGui::Text("%f %f %f %f", d_viewLocation.getValue().Min.x,
                                   d_viewLocation.getValue().Min.y,
                                   d_viewLocation.getValue().Max.x,
                                   d_viewLocation.getValue().Max.y);
        ImGui::SetCursorPos(posNow);

        handleViewResetPosition();
        ed::Begin("Node editor");
            showNodes();

            actionPinMenu(mw);
            actionNodeMenu(mw);
            actionContextMenu();
            actionDoubleClick(mw);

            mouseClickPorts();
            menuDelete();
            m_nodeLayout.node_draw(this);
        ed::End();

        m_node_insight.draw(this);

        processActions();
        testKeys();

        m_contextSelection.postDrawContextSelection();

        ImGui::EndChild();

        ImGui::EndChild();

        core::helper::AdvancedTimer::stepEnd(timer);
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

    void processActions() {
        auto action = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(m_Editor)->GetCurrentAction();
        if (action == NULL) return;

        if (ax::NodeEditor::Detail::DragAction * a = action->AsDrag()) {
            for (unsigned i=0;i<a->m_Objects.size();i++) {
                auto obj = a->m_Objects[i]->ID().AsPointer<NodeActionGui>();
                obj->dragAction(this);
            }
        } else if (ax::NodeEditor::Detail::SizeAction * a = action->AsSize()) {
            auto obj = a->m_SizedNode->ID().AsPointer<NodeActionGui>();
            obj->resizeAction(this);
        } /*else if (ax::NodeEditor::Detail::SelectAction * a = action->AsSelect()) {
            std::cout << "s=" << a->m_CandidateObjects.size() << std::endl;
            std::cout << "o=" << a->m_SelectedObjectsAtStart.size() << std::endl;
            for (unsigned i=0;i<a->m_CandidateObjects.size();i++) {
                if (a->m_CandidateObjects[i]->AsNode() == NULL) continue;

                auto obj = a->m_CandidateObjects[i]->AsNode()->ID().AsPointer<NodeActionGui>();
                obj->selectAction(this);
            }
        }*/
    }

    ax::NodeEditor::EditorContext * getEditor() { return m_Editor; }

    inline const std::string & getContextId() const { return m_contextSelection.getCid(); }

    inline ax::NodeEditor::Detail::EditorContext* getNodeEditor() {
        return (ax::NodeEditor::Detail::EditorContext*) m_Editor;
    }

    bool show_data_links() { return m_show_data_links; }
    bool show_signals() { return m_show_signals; }
    bool show_tasks() { return m_show_tasks; }

    void try_group_or_ungroup(ed::NodeId id) {
        m_grouping_group = 0;

        for (auto it=core::Context::getRootContext()->getGroups().cbegin();it!=core::Context::getRootContext()->getGroups().cend();it++) {
            auto group_gui = (*it)->internalData().get_or_create<BaseNodeGui,GroupNodeGui>(*it);
            if (group_gui==NULL) continue;
            if (group_gui->getGroupId() != 0) continue;

            m_grouping_group = group_gui->can_group(getContextId(), id, this);
            if (m_grouping_group) return; //already find in childs of the group
        }
    }

    void do_group_or_ungroup(ed::NodeId id) {
        m_grouping_group = 0;

        NodeActionGui * actiongui = id.AsPointer<NodeActionGui>();
        if (!actiongui) return;
        BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
        if (!nodegui) return;

        for (auto it=core::Context::getRootContext()->getGroups().cbegin();it!=core::Context::getRootContext()->getGroups().cend();it++) {
            auto group_gui = (*it)->internalData().get<BaseNodeGui,GroupNodeGui>();
            if (group_gui==NULL) continue;
            if (group_gui->getGroupId()!=0) continue;

            ed::NodeId group_id = group_gui->can_group(getContextId(), id, this);
            if (group_id) {
                auto to_group = group_id.AsPointer<BaseNodeGui>();
                if (! to_group) continue;
                nodegui->group(to_group->getNode().lock()->getId());
                return;
            }
        }

        if (nodegui->isGrouped(getContextId()))
            nodegui->ungroup();
    }

    const std::map<std::string,Vec4f> & getTagColors() { return m_tag_color; }

    void clearTagColors(const std::string & tag) { m_tag_color.erase(tag); }

    void setTagColors(const std::string & tag,const Vec4f c) { m_tag_color[tag] = c; }

    void loadFromXml(core::helper::TreeElement::SPtr c) override {

        for (auto it=c->childs().cbegin();it!=c->childs().cend();it++) {
            core::helper::TreeElement::SPtr e = *it;

            if (e->Value() == std::string("Tag")) {
                std::string tag;
                Vec4f color;

                e->getAttribute("tag",tag);
                e->getAttribute("color",color);

                m_tag_color[tag] = color;
            }
        }
    }

    void saveToXml(core::helper::TreeElement::SPtr c) override {
        for (auto it=m_tag_color.cbegin();it!=m_tag_color.cend();it++) {
            core::helper::TreeElement::SPtr t = core::helper::TreeElement::create("Tag");
            t->setAttribute("tag",it->first);
            t->setAttribute("color",it->second);
            c->insertEndChild(t);
        }
    }

private:
    GuiPinData * m_startLinkPin;
    GuiPinData * m_endLinkPin;

    ax::NodeEditor::EditorContext* m_Editor;

    unsigned m_reset_view_later;    
    bool m_save_view;
    float m_menuWidth, m_rightPaneWidth;

    SelectionInsight m_selectionPane;
    ContextSelection m_contextSelection;
    NodeLayout m_nodeLayout;
    StyleEditor m_styleEditor;
    NodeInsight m_node_insight;
    ParamEditor m_param_editor;

    ImVec2 openPopupPosition;
    ed::NodeId m_contextNodeId;
    ed::PinId m_contextPinId;

    char m_buffer[256];

    bool m_show_data_links;
    bool m_show_signals;
    bool m_show_tasks;

    ed::NodeId m_grouping_group;

    std::map<std::string,Vec4f> m_tag_color;
};

}
