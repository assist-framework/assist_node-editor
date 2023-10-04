#pragma once

#include <string>
#include <vector>
#include <map>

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
#include <assist/core/visual/NodePopup.h>


#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/properties.hpp>
#include <boost/graph/graph_traits.hpp>
#include <boost/graph/planar_canonical_ordering.hpp>
#include <boost/graph/make_biconnected_planar.hpp>
#include <boost/graph/is_straight_line_drawing.hpp>
#include <boost/graph/chrobak_payne_drawing.hpp>
#include <boost/graph/boyer_myrvold_planar_test.hpp>
#include <boost/graph/make_connected.hpp>
#include <boost/graph/make_maximal_planar.hpp>
#include <boost/graph/fruchterman_reingold.hpp>
#include <boost/graph/random_layout.hpp>
#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/topology.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/random/linear_congruential.hpp>
#include <boost/progress.hpp>
#include <boost/shared_ptr.hpp>


using namespace boost;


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
    , m_save_view(true)
    , m_scale_x(50.0)
    , m_scale_y(50.0)
    , m_attraction(0.5)
    , m_attractionPower(2)
    , m_repulsion(0.6)
    , m_repulsionPower(3)
    , m_coolingIterations(100)
    , m_coolingTemp(5.0)
{
        ed::Config config;
        config.SettingsFile = NULL;

        m_Editor = ed::CreateEditor(&config);

        m_startLinkPin = NULL;
        m_endLinkPin = NULL;

        m_showStyleEditor = false;
        m_showGraphEdit = false;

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
//                for(auto param : n->getParams()) {
//                    if (param->getName()!=std::string("name"))
//                        currObject.setAttribute(param->getName(),param->getValueString());
//                }

                core::TaskNode::SPtr copiedTaskNode;
                core::BaseDataNode::SPtr copiedDataNode;
                if ((copiedTaskNode = std::dynamic_pointer_cast<core::TaskNode>(n))) {
                    core::TaskNode::SPtr newTask = core::Context::getRootContext()->createTask(&currObject).lock();
                    if (newTask) {
                        taskParentChildMap[copiedTaskNode.get()] = newTask;

                        //copy params
                        for(auto param : n->getParams()) {
                            if (param->getName()!=std::string("name"))
                                newTask->setAttribute(param->getName(),param->getValueString());
                        }
                    }

                } else if ((copiedDataNode = std::dynamic_pointer_cast<core::BaseDataNode>(n))) {
                    core::BaseDataNode::SPtr newData = core::Context::getRootContext()->createData(&currObject).lock();
                    if (newData) {
                        dataParentChildMap[copiedDataNode.get()] = newData;

                        //copy params
                        for(auto param : n->getParams()) {
                            if (param->getName()!=std::string("name"))
                                newData->setAttribute(param->getName(),param->getValueString());
                        }
                    }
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

            for (auto it=core::ObjectFactory::getFactories().cbegin();it!=core::ObjectFactory::getFactories().cend();it++) {
                const core::ObjectFactory * factory = it->second;

                if (draw_menu_tree(factory->getName().c_str(),
                                   NamespaceMapEntries::parse(factory), arg_data, filter.c_str())) {

                    core::BaseNode::SPtr node = core::Context::getRootContext()->createObject(&arg_data).lock();
                    if (core::BaseDataNode::SPtr n = std::dynamic_pointer_cast<core::BaseDataNode>(node)) {
                        DataNodeGui* gui = new DataNodeGui(n);
                        gui->setPosition(getContextId(),openPopupPosition.x,openPopupPosition.y);
                        n->internalData().set<BaseNodeGui>(gui);
                    } else if (core::TaskNode::SPtr t = std::dynamic_pointer_cast<core::TaskNode>(node)) {
                        NodeTaskGui* gui = new NodeTaskGui(t);
                        gui->setPosition(getContextId(),openPopupPosition.x,openPopupPosition.y);
                        t->internalData().set<BaseNodeGui>(gui);
                    }
                }
            }

//            core::BaseObjectDescription arg_task;
//            if (draw_menu_tree("Task", NamespaceMapEntries::parse(core::factory::TaskFactory::getEntries()), arg_task, filter.c_str())) {
//                core::TaskNode::WPtr taskNode = core::Context::getRootContext()->createTask(&arg_task);
//                auto t = taskNode.lock();
//                if (t) {
//                    NodeTaskGui* gui = new NodeTaskGui(taskNode);
//                    gui->setPosition(openPopupPosition.x,openPopupPosition.y);
//                    t->internalData().set<BaseNodeGui>(gui);
//                }
//            }


            ImGui::EndPopup();
        } else memset(m_buffer,0,256);

        ImGui::PopStyleVar();

        ed::Resume();
    }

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

        ImGui::SameLine();
        if(ImGui::Button("Graph")) {
            m_showGraphEdit = true;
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
    }

    inline void ShowGraphEdit() {
        if (!m_showGraphEdit) return;

        if (!ImGui::Begin("GraphEdit", &m_showGraphEdit))
        {
            ImGui::End();
            return;
        }

        ImGui::InputDouble("ScaleX",&m_scale_x);
        ImGui::InputDouble("ScaleY",&m_scale_y);
        ImGui::InputFloat("attraction",&m_attraction);
        ImGui::InputInt("attractionPower",&m_attractionPower);
        ImGui::InputFloat("repulsion",&m_repulsion);
        ImGui::InputInt("repulsionPower",&m_repulsionPower);
        ImGui::InputInt("coolingIterations",&m_coolingIterations);
        ImGui::InputDouble("coolingTemp",&m_coolingTemp);

        if(ImGui::Button("Compute Graph Position")) {
            doGraphPlanar();
        }

        ImGui::End();
    }

    inline void showWidgets() {
        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            DataNodeGui * gui = (*it)->internalData().get<BaseNodeGui,DataNodeGui>();

            if (! gui) continue;
            if (! gui->isInContext(getContextId())) continue;

            gui->renderWidget();
        }
    }

    inline void showNodes() {
        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            DataNodeGui * gui = (*it)->internalData().get<BaseNodeGui,DataNodeGui>();

            if (! gui) {
                gui = new DataNodeGui(*it);
                (*it)->internalData().set<BaseNodeGui>(gui);
            }

            if (getContextId() == 0) gui->draw(getContextId(),this);
            else if (gui->isInContext(getContextId())) gui->draw(getContextId(),this);
        }

        for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
            NodeTaskGui * gui = (*it)->internalData().get<BaseNodeGui,NodeTaskGui>();

            if (! gui) {
                gui = new NodeTaskGui(*it);
                (*it)->internalData().set<BaseNodeGui>(gui);
            }

            if (getContextId() == 0) gui->draw(getContextId(),this);
            else if (gui->isInContext(getContextId()))  gui->draw(getContextId(),this);
        }

        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            DataNodeGui * gui = (*it)->internalData().get<BaseNodeGui,DataNodeGui>();
            if (! gui) continue;
            if (getContextId() == 0) gui->draw_links(getContextId(),this);
            else if (gui->isInContext(getContextId())) gui->draw_links(getContextId(),this);
        }

        for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
            NodeTaskGui * gui = (*it)->internalData().get<BaseNodeGui,NodeTaskGui>();
            if (! gui) continue;
            if (getContextId() == 0) gui->draw_links(getContextId(),this);
            else if (gui->isInContext(getContextId())) gui->draw_links(getContextId(),this);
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
            m_selectionPane.draw();
        }
        ImGui::EndChild();

        ShowStyleEditor();
        ShowGraphEdit();

        ImGui::SameLine();

        ImGui::BeginChild("NodeView",ImVec2(0,0),false,ImGuiWindowFlags_NoScrollbar);

        handleViewResetPosition();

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
            menuDelete();
        ed::End();

        m_popup.draw();
        processActions();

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
                obj->dragAction(getContextId(),this);
            }
        } else if (ax::NodeEditor::Detail::SizeAction * a = action->AsSize()) {
            auto obj = a->m_SizedNode->ID().AsPointer<BaseNodeGui>();
            obj->resizeAction(getContextId(),this);
        }
    }

    ax::NodeEditor::EditorContext * getEditor() { return m_Editor; }

    unsigned getContextId() {
        return m_selectionPane.getCid();
    }

    void doGraphPlanar() {
        std::map<unsigned,BaseNodeGui*> map_graph_nodes_id;
        std::map<Connectable*,unsigned> map_graph_pin_owner;
        std::vector<LinkGui*> m_links;
        unsigned global_id = 0;
        for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
            DataNodeGui * gui = (*it)->internalData().get<BaseNodeGui,DataNodeGui>();
            if (! gui) continue;

            unsigned my_id = global_id++;

            map_graph_nodes_id[my_id] = gui;
            map_graph_pin_owner[gui] = my_id;

            gui->getLinks(m_links);
        }

        for (auto it_task=core::Context::getRootContext()->getTasks().cbegin();it_task!=core::Context::getRootContext()->getTasks().cend();it_task++) {
            auto node = (*it_task);
            NodeTaskGui * gui = (*it_task)->internalData().get<BaseNodeGui,NodeTaskGui>();
            if (! gui) continue;

            unsigned my_id = global_id++;

            for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
                TaskPinGui * data_link = (*it)->internalData().get<TaskPinGui>();
                if (! data_link) continue;
                map_graph_nodes_id[my_id] = gui;
                map_graph_pin_owner[data_link] = my_id;
                data_link->getLinks(m_links);
            }

            for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
                TaskPinGui * data_link = (*it)->internalData().get<TaskPinGui>();
                if (! data_link) continue;
                map_graph_nodes_id[my_id] = gui;
                map_graph_pin_owner[data_link] = my_id;
                data_link->getLinks(m_links);
            }

            for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
                TaskPinGui * data_link = (*it)->internalData().get<TaskPinGui>();
                if (! data_link) continue;
                map_graph_nodes_id[my_id] = gui;
                map_graph_pin_owner[data_link] = my_id;
                data_link->getLinks(m_links);
            }

            for (auto it=node->getOutputData().cbegin();it!=node->getOutputData().cend();it++) {
                TaskPinGui * data_link = (*it)->internalData().get<TaskPinGui>();
                if (! data_link) continue;
                map_graph_nodes_id[my_id] = gui;
                map_graph_pin_owner[data_link] = my_id;
                data_link->getLinks(m_links);
            }

            for (auto it=node->getSignal().cbegin();it!=node->getSignal().cend();it++) {
                TaskPinGui * data_link = (*it)->internalData().get<TaskPinGui>();
                if (! data_link) continue;
                map_graph_nodes_id[my_id] = gui;
                map_graph_pin_owner[data_link] = my_id;
                data_link->getLinks(m_links);
            }

            for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
                TaskPinGui * data_link = (*it)->internalData().get<TaskPinGui>();
                if (! data_link) continue;
                map_graph_nodes_id[my_id] = gui;
                map_graph_pin_owner[data_link] = my_id;
                data_link->getLinks(m_links);
            }
        }


        // Create the graph - a maximal planar graph on 7 vertices. The functions
        // planar_canonical_ordering and chrobak_payne_straight_line_drawing both
        // require a maximal planar graph. If you start with a graph that isn't
        // maximal planar (or you're not sure), you can use the functions
        // make_connected, make_biconnected_planar, and make_maximal_planar in
        // sequence to add a set of edges to any undirected planar graph to make
        // it maximal planar.

        typedef boost::rectangle_topology<> topology_type;
        typedef topology_type::point_type point_type;

        typedef adjacency_list< listS, vecS, undirectedS,
            property< vertex_name_t, std::string > >
            Graph;

        Graph g(global_id);
        for (unsigned i=0;i<m_links.size();i++) {
            auto pin_in = m_links[i]->getPinIn();
            auto pin_out = m_links[i]->getPinOut();

            if (pin_in == NULL) continue;
            if (pin_out == NULL) continue;

            auto it1 = map_graph_pin_owner.find(pin_in->getOwner());
            auto it2 = map_graph_pin_owner.find(pin_out->getOwner());

            if (it1 == map_graph_pin_owner.cend()) continue;
            if (it2 == map_graph_pin_owner.cend()) continue;

            unsigned id1 = it1->second;
            unsigned id2 = it2->second;

            add_edge(id1,id2,g);
        }

        typedef std::vector< point_type > PositionVec;
        PositionVec position_vec(num_vertices(g));
        typedef iterator_property_map< PositionVec::iterator,
            property_map< Graph, vertex_index_t >::type >
            PositionMap;
        PositionMap position(position_vec.begin(), get(vertex_index, g));

        double width = m_scale_x;
        double height = m_scale_y;

        minstd_rand gen;
        topology_type topo(gen, -width / 2, -height / 2, width / 2, height / 2);
        random_graph_layout(g, position, topo);



        const auto attraction =
            [=](auto /*e*/, double k, double d, const auto& ) -> double {
            return m_attraction * std::pow(d, m_attractionPower) / k;
        };
        const auto repulsion =
            [=](auto /*v1*/, auto /*v2*/, double k, double d, const auto&) -> double {
            return m_repulsion * std::pow(k, m_repulsionPower) / d;
        };

        const auto force_pairs = all_force_pairs();
        const auto cooling = linear_cooling<double>(m_coolingIterations, m_coolingTemp);

        auto displacements = std::vector<typename topology_type::point_difference_type>(global_id);

        fruchterman_reingold_force_directed_layout(g, position, topo,
                                                   attraction,
                                                       repulsion,
                                                       force_pairs,
                                                       cooling,
                                                   make_iterator_property_map(displacements.begin(),
                                                                              boost::identity_property_map{}));

        graph_traits< Graph >::vertex_iterator vi, vi_end;
        for (boost::tie(vi, vi_end) = vertices(g); vi != vi_end; ++vi)
        {
            unsigned nodeid = *vi;
            auto it = map_graph_nodes_id.find(nodeid);
            if (it==map_graph_nodes_id.cend()) continue;

            BaseNodeGui * node = it->second;
            node->setPosition(getContextId(), position[*vi][0],position[*vi][1]);
        }
    }

private:
    GuiPinData * m_startLinkPin;
    GuiPinData * m_endLinkPin;

    ax::NodeEditor::EditorContext* m_Editor;

    bool m_showStyleEditor;
    bool m_styleEditorChanded;
    bool m_showGraphEdit;

    unsigned m_reset_view_later;

    bool m_save_view;

    float m_rightPaneWidth;

    SelectionInsight m_selectionPane;
    NodePopup m_popup;

    ImVec2 openPopupPosition;
    char m_buffer[256];
    double m_scale_x,m_scale_y;

    float m_attraction      = 0.5;
    int   m_attractionPower = 2;
    float m_repulsion       = 0.6;
    int   m_repulsionPower  = 3;
    int m_coolingIterations = 100;
    double m_coolingTemp       = 5.0;
};

}
