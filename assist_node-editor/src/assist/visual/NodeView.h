#pragma once

#include <string>
#include <vector>
#include <map>

#include <assist/core/ObjectFactory.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/ObjectFactory.h>

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/window/ImguiWindow.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/Utils.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/MenuNodeView.h>

#include <assist/visual/custom_gui/CustomGUI/NamespaceMapEntries.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/Links.h>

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

class GroupNodeGui;

class NodeView : public BaseCustomGUI {
    friend class MenuNodeView;

public:

//    Params<Vec4f> p_data_color;
//    Params<Vec4f> p_group_color;
    Params<ImRect> d_viewLocation;
//    Params <float> p_resizePadding;
//    Params <float> p_nodeRounding;
//    Params <float> p_borderWidth;
//    Params <float> p_selectionWidth;
    Params<double> d_menu_width;

    NodeView()
//    : p_task_color(_init(Vec4f(0.15,0.15,0.15, 0.9), "task_color","Task color"))
//    , p_data_color(_init(Vec4f(0.4, 0.08, 0.08, 0.9), "data_color","Data color"))
//    , p_group_color(_init(Vec4f(0.18, 0.4, 0.08, 0.9), "group_color","Data color"))
    : d_viewLocation(_init("viewLocation", "view location"))
//    , p_resizePadding(_init(4.0f, "resizePadding", "Resize padding"))
//    , p_nodeRounding(_init(12.0f, "nodeRounding", "Resize padding"))
//    , p_borderWidth(_init(1.5f, "borderWidth", "Resize padding"))
    , d_menu_width(_init(200.0, "menu_width", "Resize padding"))
    , m_context_id("")
    , m_reset_view_later(0)
    , m_save_view(true)
    , m_show_data_links(true)
    , m_show_signals(true)
    , m_show_tasks(true)
    , m_show_widget(true)
    , m_show_flow(false)
    {
        ed::Config config;
        config.SettingsFile = NULL;

        m_Editor = ed::CreateEditor(&config);

        m_startLinkPin = NULL;
        m_endLinkPin = NULL;



        memset(m_buffer,0,256);

        ed::SetCurrentEditor(m_Editor);
        auto& editorStyle = ed::GetStyle();
        editorStyle.Colors[ed::StyleColor_NodeBg] = ImVec4(0,0,0,0);
        editorStyle.FlowDuration = 0.1;

        m_task_color = Vec4f(0.15,0.15,0.15, 0.9);
        m_data_color = Vec4f(0.4, 0.08, 0.08, 0.9);
        m_group_color = Vec4f(0.18, 0.4, 0.08, 0.9);
        m_block_color = Vec4f(0.1, 0.0, 0.3, 0.9);

        m_resizePadding = 4.0f;

        m_reset_view_later = 5;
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
            std::map<BaseNodeGui*,core::BaseNode * > parentChildMap;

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

                core::BaseNode::SPtr newNode = nodegui->duplicate(this);
                if (newNode) {
                    core::Context::getRootContext()->addNode(std::shared_ptr<core::BaseNode>(newNode));
                    parentChildMap[nodegui] = newNode.get();
                }
            }

            //should seach connection from sockets
            // for(auto it=parentChildMap.cbegin();it!=parentChildMap.cend();it++) {
            //     BaseNodeGui* gui = it->first;
            //     gui->connect_duplicate(parentChildMap);
            // }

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
                BaseSocket * startPin = startPinId.AsPointer<BaseSocket>();
                BaseSocket * endPin   = endPinId.AsPointer<BaseSocket>(); //cast pointer address to basedata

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

                    nodegui->deleteNode();


                }
            }
        }
        ed::EndDelete();
    }

    // Vec4f getColor(ed::NodeId gui) {
    //     if (gui == m_grouping_group) return Vec4f(0,255,0,255);

    //     NodeActionGui * actiongui = gui.AsPointer<NodeActionGui>();
    //     if (!actiongui) return Vec4f(0,0,0,255);

    //     BaseNodeGui * nodegui = dynamic_cast<BaseNodeGui*>(actiongui);
    //     if (!nodegui) return Vec4f(0,0,0,255);

    //     if (!nodegui->getTag().empty()) {
    //         auto node_editor = core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
    //         auto it = node_editor->getTagColors().find(nodegui->getTag());
    //         if (it!=node_editor->getTagColors().cend()) return it->second;
    //     }

    //     if (dynamic_cast<DataNodeGui*>(nodegui)) return m_data_color;
    //     else if (dynamic_cast<NodeTaskGui*>(nodegui)) return m_task_color;
    //     else if (dynamic_cast<GroupNodeGui*>(nodegui)) return m_group_color;

    //     return Vec4f(0,0,0,255);
    // }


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

            if (filter.empty()) {
                if (ImGui::MenuItem("Group")) {
                    auto group = NodeEditor::createGroup();
                    group->setPosition(getContextId(),openPopupPosition.x,openPopupPosition.y);
                }
            }

            for (auto it=core::ObjectFactory::getFactories().cbegin();it!=core::ObjectFactory::getFactories().cend();it++) {
                const core::ObjectFactory * factory = it->second;

                NamespaceMapEntries<core::ClassEntry>::SPtr parsed = NamespaceMapEntries<core::ClassEntry>::parse(factory->iterator());

                if (auto entry = draw_menu_tree<core::ClassEntry>(factory->getName().c_str(), parsed, filter.c_str())) {
                    core::BaseNode::SPtr node = core::ObjectFactory::create(entry);
                    if (node) {
                        core::Context::getRootContext()->addNode(node);
                        node->init();

                        auto gui = NodeEditor::toGui(node.get());
                        if (gui) gui->setPosition(getContextId(),openPopupPosition.x,openPopupPosition.y);
                    }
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
        if (actiongui) actiongui->doubleClickAction(this);

        auto pinid = ed::GetDoubleClickedPin();
        BaseSocket * puigui = pinid.AsPointer<BaseSocket>();
        if (puigui) puigui->doubleClickAction(this);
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

        BaseSocket * pin_gui = m_contextPinId.AsPointer<BaseSocket>();
        if (pin_gui == NULL) return;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
        ed::Suspend();
        pin_gui->menuAction(this);
        ImGui::PopStyleVar();

        ed::Resume();
    }

    const ImRect& getClipRect() {
        return reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
    }

    inline void showWidgets(int tabs_y) {
        const auto & nodes = core::Context::getRootContext()->getNodes();
        for (auto it=nodes.cbegin();it!=nodes.cend();it++) {
            BaseNodeGui * gui = NodeEditor::toGui((*it).get());
            if (! gui) continue;

            if (! gui->isInContext(getContextId())) continue;
            auto* group = NodeEditor::getContext()->getGroup(gui);
            if(group && ! group->isExpanded()) continue;

            gui->renderWidget(tabs_y,this);
        }
    }

    inline void showNodes() {
        auto & m_links = NodeEditor::getContext()->m_links;
        m_links.clear();

        //First clear nodes in groups (in case of delete)
        for (auto it=NodeEditor::getContext()->getGroups().cbegin();it!=NodeEditor::getContext()->getGroups().cend();it++) {
            auto gui = (*it);
            gui->clear_childs();
        }

        // Gather connected links
        const auto & nodes = core::Context::getRootContext()->getNodes();
        for (auto it=nodes.cbegin();it!=nodes.cend();it++) {
            auto gui = NodeEditor::toGui((*it).get());
            
            if (gui==NULL) continue;
            if (! gui->isInContext(getContextId())) continue;

            gui->get_links(m_links);
        }

        // Update visibility flags
        for(LinkGui* link : m_links) {            
            link->getInputSocket()->force_visible(link->getOutputSocket());
            link->getOutputSocket()->force_visible(link->getInputSocket());
        }

        // Then draw nodes
        for (auto it=nodes.cbegin();it!=nodes.cend();it++) {
            auto gui = NodeEditor::toGui((*it).get());
            if (! gui->isInContext(getContextId())) continue;
            gui->draw(this); // if nodes are group they will push themself in the group ==> not display here
        }

        //Then draw groups
        for (auto it=NodeEditor::getContext()->getGroups().cbegin();it!=NodeEditor::getContext()->getGroups().cend();it++) {
            auto gui = (*it);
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
        m_tooltip = NULL;

        ImGui::BeginChild("NodeView");

        ed::SetCurrentEditor(m_Editor);

        float width = d_menu_width.getValue();
        float rightPaneWidth = ImGui::GetContentRegionAvail().x-width;

        if (width>=MINIMUM_SPLITTER_WIDTH) {
            if (Splitter("##Splitter", true, 4.0f, &width, &rightPaneWidth, MINIMUM_SPLITTER_WIDTH, MINIMUM_SPLITTER_WIDTH)) {
                d_menu_width.setValue(width);
            }

            ImGui::BeginChild("MenuNodeViewSelection", ImVec2(width, 0), false);
            m_menu.update();
            m_menu.showMenu(this);
            ImGui::EndChild();

            ImGui::SameLine();
        }

        ImGui::BeginChild("NodeView",ImVec2(rightPaneWidth,0),false,ImGuiWindowFlags_NoScrollbar);

        auto posTab = ImGui::GetCursorPos();

        m_menu.preDraw(this);

        auto posNow = ImGui::GetCursorPos();
        if (m_show_widget) showWidgets(posNow.y - posTab.y);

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

        m_menu.postDraw(this);

        processActions();

        ImGui::EndChild();
        ImGui::EndChild();

        if (m_tooltip) {
            ImGui::SetNextWindowPos(ImGui::GetMousePos() + ImVec2(16,16));
            ImGui::BeginTooltip();
                m_draw_tool_tip();
            ImGui::EndTooltip();
        }
    }

    void handleViewResetPosition() {
//        if (m_reset_view_later == 0 && m_save_view) {
//            d_viewLocation.setValue(getClipRect());
//            m_reset_view_later=-1;
//        }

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
                auto node = a->m_Objects[i]->AsNode();
                if (node==NULL) continue;
                auto obj = node->m_ID.AsPointer<NodeActionGui>();
                obj->dragAction(this);

                if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
                    try_group_or_ungroup(obj->getId());
                }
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


        if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl)) {
            const ImGuiIO& io = ImGui::GetIO();
            if (io.MouseReleased[ImGuiMouseButton_Left]) {
                do_group_or_ungroup();
            }
        } else {
            m_grouping_group = NULL;
        }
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
        for (auto it=NodeEditor::getContext()->getGroups().cbegin();it!=NodeEditor::getContext()->getGroups().cend();it++) {
            GroupNodeGui::SPtr group_gui = *it;

            m_grouping_group = group_gui->can_group(getContextId(), id, this);
            if (m_grouping_group) return; //already find in childs of the group
        }
    }

    void do_group_or_ungroup() {
        std::vector<ed::NodeId> selectedNodesId;
        selectedNodesId.resize(ed::GetSelectedObjectCount());
        int nodeCount = ed::GetSelectedNodes(selectedNodesId.data(), static_cast<int>(selectedNodesId.size()));
        selectedNodesId.resize(nodeCount);

        auto action = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(m_Editor)->GetCurrentAction();
        if (action != NULL) {
            if (ax::NodeEditor::Detail::DragAction * a = action->AsDrag()) {
                for (unsigned i=0;i<a->m_Objects.size();i++) {
                    auto node = a->m_Objects[i]->AsNode();
                    if (node) selectedNodesId.push_back(node->m_ID);
                }
            }
        }

        std::set<BaseNodeGui*> selectedNodes;
        for (unsigned i=0;i<selectedNodesId.size();i++) {
            NodeActionGui * act = selectedNodesId[i].AsPointer<NodeActionGui>();
            if (BaseNodeGui* nodegui = dynamic_cast<BaseNodeGui*>(act)) {
                if (nodegui == m_grouping_group) continue;
                selectedNodes.insert(nodegui);
            }
        }

        if (m_grouping_group) {
            m_grouping_group->setGroup(this,selectedNodes);
        } else {
            for (auto it = selectedNodes.cbegin();it!=selectedNodes.cend();it++) {
                auto g = NodeEditor::getContext()->getGroup(*it);
                if (g) g->ungroup(this,*it);
            }
        }

        m_grouping_group=NULL;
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
    Vec4f & get_block_color() { return m_block_color; }

    float & get_resizePadding() { return m_resizePadding; }

    inline BaseNodeGui * getGroupingGroup() { return m_grouping_group;}

    MenuNodeView * getMenu() { return &m_menu; }

    const std::vector<LinkGui * > & getLinks() { return NodeEditor::getContext()->m_links; }

    void draw_tool_tip(void * t,std::function<void()> d) {
        m_tooltip = t;
        m_draw_tool_tip = d;
    }

private:
    BaseSocket * m_startLinkPin;
    BaseSocket * m_endLinkPin;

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
    Vec4f m_block_color;

    float m_resizePadding;

    MenuNodeView m_menu;

    char m_buffer[256];

    ImVec2 openPopupPosition;
    ed::NodeId m_contextNodeId;
    ed::PinId m_contextPinId;

    GroupNodeGui * m_grouping_group;

    void * m_tooltip;
    std::function<void()> m_draw_tool_tip;
};



}
