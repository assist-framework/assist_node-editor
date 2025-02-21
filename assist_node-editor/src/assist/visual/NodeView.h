#pragma once

#include <string>
#include <vector>
#include <map>

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/nodes/DataNode.h>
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
#include <assist/visual/MenuNodeView.h>
#include <assist/visual/NodeInsight.h>

#include <assist/visual/custom_gui/CustomGUI/NamespaceMapEntries.h>
#include <assist/visual/ActionMenuNodeFactory.h>
#include <assist/visual/NodeEditor.h>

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
    friend class MenuNodeView;

public:

//    Params<Vec4f> p_task_color;
//    Params<Vec4f> p_data_color;
//    Params<Vec4f> p_group_color;
    Data <ImRect> d_viewLocation;
//    Params <float> p_resizePadding;
//    Params <float> p_nodeRounding;
//    Params <float> p_borderWidth;
//    Params <float> p_selectionWidth;

    NodeView()
//    : p_task_color(initParams(&p_task_color,Vec4f(0.15,0.15,0.15, 0.9), "task_color","Task color"))
//    , p_data_color(initParams(&p_data_color,Vec4f(0.4, 0.08, 0.08, 0.9), "data_color","Data color"))
//    , p_group_color(initParams(&p_group_color,Vec4f(0.18, 0.4, 0.08, 0.9), "group_color","Data color"))
    : d_viewLocation(initData(&d_viewLocation, "viewLocation", "view location"))
//    , p_resizePadding(initParams(&p_resizePadding, 4.0f, "resizePadding", "Resize padding"))
//    , p_nodeRounding(initParams(&p_nodeRounding, 12.0f, "nodeRounding", "Resize padding"))
//    , p_borderWidth(initParams(&p_borderWidth, 1.5f, "borderWidth", "Resize padding"))
//    , p_selectionWidth(initParams(&p_selectionWidth, 3.0f, "selectionWidth", "Resize padding"))
    , m_context_id("")
    , m_reset_view_later(0)
    , m_save_view(true)
    , m_show_data_links(true)
    , m_show_signals(true)
    , m_show_tasks(true)
    , m_show_widget(true)
    , m_show_flow(true)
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
        editorStyle.FlowDuration = 0.1;

        m_task_color = Vec4f(0.15,0.15,0.15, 0.9);
        m_data_color = Vec4f(0.4, 0.08, 0.08, 0.9);
        m_group_color = Vec4f(0.18, 0.4, 0.08, 0.9);
        m_resizePadding = 4.0f;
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

    void testKeys() override {
        BaseCustomGUI::testKeys();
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
                core::Context::getRootContext()->addNode(newNode);

                if (core::TaskNode::SPtr newTask = std::dynamic_pointer_cast<core::TaskNode>(newNode)) {
                    taskParentChildMap[newTask.get()] = newTask;

                    //copy params
                    for(auto param : n->getParams()) {
                        if (param->getName()!=std::string("name"))
                            newTask->setAttribute(param->getName(),param->getValueString());
                    }

                    BaseNodeGui::SPtr internalData = NodeGuiFactory::create(newTask);
                    if (internalData) {
                        internalData->setPosition(getContextId(),nodegui->getPosition(getContextId()) + Vec2d(50,0));
                    }
                } else if (core::BaseDataNode::SPtr newData = std::dynamic_pointer_cast<core::BaseDataNode>(newNode)) {
                    dataParentChildMap[newData.get()] = newData;

                    //copy params
                    for(auto param : n->getParams()) {
                        if (param->getName()!=std::string("name"))
                            newData->setAttribute(param->getName(),param->getValueString());
                    }

                    BaseNodeGui::SPtr internalData = NodeGuiFactory::create(newData);
                    if (internalData) {
                        internalData->setPosition(getContextId(),nodegui->getPosition(getContextId()) + Vec2d(50,0));
                        internalData->resize(getContextId(),nodegui->getSize(getContextId())[0],nodegui->getSize(getContextId())[1]);
                    }

                }
			}

//			//link creation
//            for(std::pair<const core::TaskNode*,core::TaskNode::SPtr> currPC : taskParentChildMap)
//			{
//				for(auto & link : currPC.first->getInputLinks())
//				{
//					core::BaseDataNode* linkedData = dynamic_cast<core::BaseDataNode*>(link->getLinked());
//					if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
//                        currPC.second->getInputLink(link->getName()).lock()->connect(dataParentChildMap[linkedData].get());

//					core::BaseDataLinkInOut* linkedInout = dynamic_cast<core::BaseDataLinkInOut*>(link->getLinked());
//					if(! linkedInout) continue;
//					core::TaskNode* tn = dynamic_cast<core::TaskNode*>(linkedInout->getOwner());
//					if (! tn) continue;

//					if (taskParentChildMap.find(tn) != taskParentChildMap.end())
//                        currPC.second->getInputLink(link->getName()).lock()->connect(taskParentChildMap[tn]->getInOutputLink(linkedInout->getName()).lock().get());

//				}
//				for(auto & link : currPC.first->getOutputLinks())
//				{
//					core::BaseDataNode* linkedData = dynamic_cast<core::BaseDataNode*>(link->getLinked());
//					if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
//                        currPC.second->getOutputLink(link->getName()).lock()->connect(dataParentChildMap[linkedData].get());
//				}

//				for(auto & link : currPC.first->getInOutputLinks())
//				{
//					core::BaseDataNode* linkedData = dynamic_cast<core::BaseDataNode*>(link->getLinked());
//					if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
//					{
//                        currPC.second->getInOutputLink(link->getName()).lock()->connect(dataParentChildMap[linkedData].get());
//						continue;
//					}

//					core::BaseDataLinkInOut* linkedInout = dynamic_cast<core::BaseDataLinkInOut*>(link->getLinked());
//					if(! linkedInout) continue;
//					core::TaskNode* tn = dynamic_cast<core::TaskNode*>(link->getOwner());
//					if (! tn) continue;

//					if(taskParentChildMap.find(tn) != taskParentChildMap.end()) {
//                        currPC.second->getInOutputLink(link->getName()).lock()->connect(taskParentChildMap[tn]->getInOutputLink(linkedInout->getName()).lock().get());
//					}
//				}
//			}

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
                    std::cout << "QUERRY" << std::endl;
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
            auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
            auto it = node_editor->getTagColors().find(nodegui->getTag());
            if (it!=node_editor->getTagColors().cend()) return it->second;
        }

        if (dynamic_cast<DataNodeGui*>(nodegui)) return m_data_color;
        else if (dynamic_cast<NodeTaskGui*>(nodegui)) return m_task_color;
        else if (dynamic_cast<GroupNodeGui*>(nodegui)) return m_group_color;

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

            if (filter.empty()) {
                if (ImGui::MenuItem("Group")) {
                    auto group = NodeEditor::createGroup();
                    group->setPosition(getContextId(),openPopupPosition.x,openPopupPosition.y);

                    ImGui::EndMenu();
                }
            }

            core::BaseObjectDescription arg_data;
            for (auto it=core::ObjectFactory::getFactories().cbegin();it!=core::ObjectFactory::getFactories().cend();it++) {
                const core::ObjectFactory * factory = it->second;

                if (draw_menu_tree(factory->getName().c_str(),
                                   NamespaceMapEntries::parse(factory), arg_data, filter.c_str())) {

                    core::BaseNode::SPtr node = core::Context::getRootContext()->createNode(&arg_data);
                    if (node) {
                        auto gui = NodeGuiFactory::create(node);
                        if (gui) {
                            gui->setPosition(getContextId(),openPopupPosition.x,openPopupPosition.y);
                        }
                        core::Context::getRootContext()->addNode(node);
                        node->init();

                        //Shouldn't we try to draw tasks as well ?
                        BaseNodeGui::SPtr nodegui = NodeGuiFactory::getFactory()->create(node);
                        if (nodegui) {
                            node->internalData().set<BaseNodeGui>(nodegui);
                            nodegui->setPosition(getContextId(),openPopupPosition.x,openPopupPosition.y);
                        }

//                        for (auto it = node->getParams().cbegin();it!=node->getParams().cend();it++) {
//                            if (std::dynamic_pointer_cast<core::BaseDataOut>(*it)) {
//                                (*it)->internalData().get_or_create<ParamExportOut>();
//                            }
//                        }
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

    void actionPinMenu(MainWindow * /*mw*/) {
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

            ActionMenuFactory::draw_as_tree(pin);

            ImGui::EndPopup();
        }

        ImGui::PopStyleVar();
        ed::Resume();
    }

    const ImRect& getClipRect() {
        return reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
    }

    inline void showWidgets(int tabs_y) {
        const auto & nodes = NodeEditor::getContext()->getNodes();
        for (auto it=nodes.cbegin();it!=nodes.cend();it++) {
            BaseNodeGui::SPtr gui = (*it).lock();
            if (! gui) continue;

            if (! gui->isInContext(getContextId())) continue;

            gui->renderWidget(tabs_y,this);
        }

        const auto & groups = NodeEditor::getContext()->getGroups();
        for (auto it=groups.cbegin();it!=groups.cend();it++) {
            auto gui = (*it);
            if (! gui) continue;

            if (! gui->isInContext(getContextId())) continue;

            gui->renderWidget(tabs_y,this);
        }
    }

    const std::vector<LinkGui*> & getLinks() { return m_links; }

    inline void showNodes() {
        m_links.clear();
        //We first update all links even if grouped or not in context
        for (auto it=NodeEditor::getContext()->getNodes().cbegin();it!=NodeEditor::getContext()->getNodes().cend();it++) {
            auto gui = (*it).lock();
            if (gui==NULL) continue;

            gui->update_links();
            gui->getLinks(m_links);
        }

        //Then we draw nodes. Here we only draw pins that are in contextex and grouped
        for (auto it=NodeEditor::getContext()->getNodes().cbegin();it!=NodeEditor::getContext()->getNodes().cend();it++) {
            auto gui = (*it).lock();
            if (gui==NULL) continue;

            if (! gui->isInContext(getContextId())) continue;

            gui->draw(this);
        }

        //Then we draw nodes. Here we only draw pins that are in contextex and grouped
        for (auto it=NodeEditor::getContext()->getGroups().cbegin();it!=NodeEditor::getContext()->getGroups().cend();it++) {
            auto gui = (*it);
            if (gui==NULL) continue;

            if (! gui->isInContext(getContextId())) continue;

            gui->draw(this);
        }

        //Then we ask all nodes to render their links (including nodes that are not in context or grouped
        //If a link is connected to a pin that hass not been rendered at the previous step
        //node editor will not crash, it will simply not render the link which is what we want
        for (unsigned i=0;i<m_links.size();i++) {
            m_links[i]->draw_link(this);
        }
    }

    void draw(MainWindow * mw) override {
        ImGui::BeginChild("NodeView");

        ed::SetCurrentEditor(m_Editor);

        m_menu.draw_menu(this);

        ImGui::BeginChild("NodeView",ImVec2(0,0),false,ImGuiWindowFlags_NoScrollbar);

        auto posTab = ImGui::GetCursorPos();

        m_menu.preDraw(this);

        auto posNow = ImGui::GetCursorPos();
        if (m_show_widget)
            showWidgets(posNow.y - posTab.y);

//        ImGui::Text("Node View");
        if (m_menu.getWidth()<MINIMUM_SPLITTER_WIDTH) {
            if (ImGui::ArrowButton("##OPEN_MENU",ImGuiDir_Right)) {
                m_menu.setWidth(200);
            }
        } else {
            if (ImGui::ArrowButton("##CLOSE_MENU",ImGuiDir_Left)) {
                m_menu.setWidth(0);
            }
        }
//        ImGui::SameLine();
//        ImGui::Text("%f %f %f %f", d_viewLocation.getValue().Min.x,
//                                   d_viewLocation.getValue().Min.y,
//                                   d_viewLocation.getValue().Max.x,
//                                   d_viewLocation.getValue().Max.y);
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

            m_menu.drawInNodeED(this);
        ed::End();

        m_insight.draw(this);
        m_menu.postDraw(this);

        processActions();

        testKeys();

        ImGui::EndChild();

        ImGui::EndChild();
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

    inline void setCid(const std::string & cid) { m_context_id = cid; }

    inline const std::string & getContextId() const { return m_context_id; }

    inline ax::NodeEditor::Detail::EditorContext* getNodeEditor() {
        return (ax::NodeEditor::Detail::EditorContext*) m_Editor;
    }

    bool show_data_links() { return m_show_data_links; }
    bool show_signals() { return m_show_signals; }
    bool show_tasks() { return m_show_tasks; }

    void try_group_or_ungroup(ed::NodeId id) {
        if (! ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) return;

        m_grouping_group = 0;

        for (auto it=NodeEditor::getContext()->getGroups().cbegin();it!=NodeEditor::getContext()->getGroups().cend();it++) {
            GroupNodeGui::SPtr group_gui = *it;

            m_grouping_group = group_gui->can_group(getContextId(), id, this);
            if (m_grouping_group) return; //already find in childs of the group
        }
    }

    void do_group_or_ungroup(ed::NodeId id) {
        if (! ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) return;
        m_grouping_group = 0;

        NodeActionGui * actiongui = id.AsPointer<NodeActionGui>();
        if (!actiongui) return;
        BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
        if (!nodegui) return;

        for (auto it=NodeEditor::getContext()->getGroups().cbegin();it!=NodeEditor::getContext()->getGroups().cend();it++) {
            auto group_gui = (*it);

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


    void loadFromXml(core::helper::TreeElement::SPtr c) override {
        m_menu.loadFromXml(c);
    }

    void saveToXml(core::helper::TreeElement::SPtr c) override {
        m_menu.saveToXml(c);
    }

    bool & get_show_flow() { return m_show_flow; }
    bool & get_save_view() { return m_save_view; }
    bool & get_show_data_links() { return m_show_data_links; }
    bool & get_show_signals() { return m_show_signals; }
    bool & get_show_tasks() { return m_show_tasks; }
    bool & get_show_widget() { return m_show_widget; }
    Vec4f & get_task_color() { return m_task_color; }
    Vec4f & get_data_color() { return m_data_color; }
    Vec4f & get_group_color() { return m_group_color; }
    float & get_resizePadding() { return m_resizePadding; }

private:
    GuiPinData * m_startLinkPin;
    GuiPinData * m_endLinkPin;

    ax::NodeEditor::EditorContext* m_Editor;

    std::string m_context_id;

    unsigned m_reset_view_later;
    bool m_save_view;
    bool m_show_data_links;
    bool m_show_signals;
    bool m_show_tasks;
    bool m_show_widget;
    bool m_show_flow;

    Vec4f m_task_color;
    Vec4f m_data_color;
    Vec4f m_group_color;

    float m_resizePadding;

    MenuNodeView m_menu;
    NodeInsight m_insight;

    char m_buffer[256];

    ImVec2 openPopupPosition;
    ed::NodeId m_contextNodeId;
    ed::PinId m_contextPinId;

    ed::NodeId m_grouping_group;

    std::vector<LinkGui*> m_links;

};



}
