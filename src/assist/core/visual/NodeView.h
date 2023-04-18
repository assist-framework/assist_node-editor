#pragma once

#include <assist/core/visual/FlowView.h>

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
#include <assist/core/visual/custom_gui/CustomGUI/Utils.h>
#include <imgui_node_editor_internal.h>



std::istream& operator>>(std::istream& in ,ImRect& cam);

std::ostream& operator<<(std::ostream& out ,const ImRect& cam);


namespace assist::visual {


class GuiLocation : public core::InternalDataContainer::InternalDataWithParams
{
public:
	core::Params <ImRect> d_viewLocation;

	GuiLocation()
			: d_viewLocation(initParams(&d_viewLocation, "viewLocation", "view location")), hasBeenApplied(false)
	{}

	bool applySavedLocationIfFirstTime(ax::NodeEditor::Detail::EditorContext *editor)
	{
		static int nbCalls = 0;
		if (nbCalls <
			4) //Don't ask me why, but node editor doesn't take NavigateTo command into account the 4 first times
		{
			++nbCalls;
			editor->NavigateTo(d_viewLocation.getValue(), true, 0.0f);

			return false;
		}
		return true;

	}

	bool hasBeenApplied;

};




class NodeView : public BaseCustomGUI {
public:

    NodeView()
	{
		m_Editor = ed::CreateEditor(NULL);

		m_alpha = 0.95;
		m_resize_padding = 2.0;
        m_startLinkPin = NULL;
        m_endLinkPin = NULL;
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


    void mouseDoubleClick(FlowView * fw)
    {

        if(ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        {
            if(ed::IsNodeSelected(ed::GetHoveredNode()))
            {
                auto obj = ed::GetHoveredNode().AsPointer<BaseNodeGui>()->getNode();
                fw->addPopUp(std::bind([obj]()
                                       {
                                           if (core::Context::getRootContext()->isObjectInContext(obj))
                                           {
                                               visual::parametrize(obj);
                                               return true;
                                           }
                                           else
                                               return false;
                                       }), obj->getName() + std::string(" parametrization"));
            }

        }
    }


    void mouseClickPorts(FlowView * /*fw*/) {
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
                        error_msg+=core::helper::NameDecoder::decodeFullName(startPin->getTypeInfo()) + std::string("\n");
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
            }
            m_startLinkPin = nullptr;
            m_endLinkPin = nullptr;
        }

        ed::EndCreate();
    }

    void showTaskInsights(FlowView * fw)
    {
        static std::chrono::system_clock::time_point s_beginHoover;

        GuiPinData * pin = ed::GetHoveredPin().AsPointer<GuiPinData>();

        if(pin == NULL)
        {
            s_beginHoover = std::chrono::system_clock::now();
            return;
        }

        if(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now() - s_beginHoover).count() > 500)
        {
            core::BaseLink * baseLink;

            DataLinkInput *linkIn;
            SignalPinGui *signalIn;
            if (linkIn = dynamic_cast<DataLinkInput *>(pin->getOwner()))
            {
                baseLink = dynamic_cast<core::BaseLink*>(linkIn->m_link);
            }
            else if (signalIn = dynamic_cast<SignalPinGui *>(pin->getOwner()))
            {
                baseLink = dynamic_cast<core::BaseLink*>(signalIn->getOwner());
            }
            else
            {
                return;
            }
            core::TaskNode *taskNode = dynamic_cast<core::TaskNode *>(baseLink->getOwner());

            if (taskNode)
            {
                ImVec2 initCursor = ImGui::GetCursorPos();
                ImGui::SetCursorPos(ImGui::GetMousePos());
                ImVec2 currCursor = ImGui::GetCursorPos();
                const auto * tasks = taskNode->getRegisteredTask(baseLink);
                std::stringstream msg;

                if(tasks)
                {
                    msg << "Callback on :" << std::endl;

                    for (auto localTask: *tasks)
                    {
                        msg << " - " << (localTask.getName().size() ? localTask.getName() : "no_name") << std::endl;
                    }
                }
                else
                {
                    msg <<"No callback"<<std::endl;
                }
                ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
                float padding = ImGui::GetTextLineHeight() ;


                ImGui::GetWindowDrawList()->AddRectFilled(currCursor + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), currCursor + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                                          ImColor(102, 126, 153), padding*0.2);
                ImGui::GetWindowDrawList()->AddText(currCursor+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );
//                ImGui::TextUnformatted(msg.str().c_str());

                ImGui::SetCursorPos(initCursor);
            }

        }
    }




    void menuDelete(FlowView * fw) {
        if (ed::BeginDelete())
        {
            ed::LinkId linkId = 0;

            while (ed::QueryDeletedLink(&linkId))
            {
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
                        core::helper::Scheduler::executeAsync([fw,node_gui](){fw->getContext()->delObject(node_gui->getNode());});
                }
            }
        }
        ed::EndDelete();
    }

    void contextMenu(FlowView * fw) {

    }
	virtual void newObjectCreated(FlowView* fw, core::BaseNode* node)
	{
		ImRect viewRect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();
		core::TaskNode* taskNode;
		core::BaseDataNode* dataNode;
		if ((taskNode = dynamic_cast<core::TaskNode*>(node))) //If it's a task
		{
			NodeTaskGui* gui = new NodeTaskGui(taskNode);
			gui->setPosition(viewRect.GetCenter());
			taskNode->internalData().set<BaseNodeGui>(gui);
		}
		else if ((dataNode = dynamic_cast<core::BaseDataNode*>(node)))
		{
			DataNodeGui* gui = new DataNodeGui(dataNode);
			gui->setPosition(viewRect.GetCenter());
			dataNode->internalData().set<BaseNodeGui>(gui);
		}

	}

    virtual void nodesDuplicated(FlowView* fw,
                                 std::unordered_map<core::TaskNode*,core::TaskNode*> taskParentChildMap,
                                 std::unordered_map<core::BaseDataNode*,core::BaseDataNode*> dataParentChildMap) override
    {
        auto & copiedNodes = fw->getSelectedNodes();

		ImVec2 topLeft(std::numeric_limits<float>::max(),std::numeric_limits<float>::max());
		ImVec2 bottomRight(-std::numeric_limits<float>::max(),-std::numeric_limits<float>::max());
		for(auto node : copiedNodes)
		{
            if(!node.second) continue;

			BaseNodeGui* nodeGui = node.first->internalData().get<BaseNodeGui>();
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

		//Node creation
		for(auto node : taskParentChildMap)
		{
            node.second->internalData().set<BaseNodeGui>(new NodeTaskGui(node.second));
            node.second->internalData().get<BaseNodeGui>()->setPosition(ImVec2(node.first->internalData().get<BaseNodeGui>()->getPosition().x(),node.first->internalData().get<BaseNodeGui>()->getPosition().y())-topLeft + copiedTopLeft);
        }
		for(auto node : dataParentChildMap)
		{
            node.second->internalData().set<BaseNodeGui>(new DataNodeGui(node.second));
            node.second->internalData().get<BaseNodeGui>()->setPosition(ImVec2(node.first->internalData().get<BaseNodeGui>()->getPosition().x(),node.first->internalData().get<BaseNodeGui>()->getPosition().y())-topLeft + copiedTopLeft);
        }

    }

    void draw(FlowView * fw) override {

		core::helper::AdvancedTimer::stepBegin("Node view");
		ed::SetCurrentEditor(m_Editor);

        //Gather the selected nodes from flow view
        auto & selectedNodes = fw->getSelectedNodes();
        for(auto data : core::Context::getRootContext()->getData())
        {
            BaseNodeGui* nodeGui = data->internalData().get<BaseNodeGui>();
            if(!nodeGui)
                continue;
            if(selectedNodes[data] )
            {
                if(!ed::IsNodeSelected( nodeGui->getId() )) ed::SelectNode(nodeGui->getId(),true); //If you select the object every time, a segfault happends when deleting the node.
            }
            else
                ed::DeselectNode(nodeGui->getId());
        }
        for(auto task : core::Context::getRootContext()->getTasks())
        {
            BaseNodeGui* nodeGui = task->internalData().get<BaseNodeGui>();
            if(!nodeGui)
                continue;
            if(selectedNodes[task])
            {
                if(!ed::IsNodeSelected( nodeGui->getId() )) ed::SelectNode(nodeGui->getId(),true);
            }
            else
                ed::DeselectNode(nodeGui->getId());
        }


		ed::Begin("Node editor", ImVec2(0, 0));



		if(fw->getContext()->internalData().get_or_create<GuiLocation>()->applySavedLocationIfFirstTime(reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())))
			fw->getContext()->internalData().get_or_create<GuiLocation>()->d_viewLocation.setValue(reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect());


		for (auto it=fw->getContext()->getData().cbegin();it!=fw->getContext()->getData().cend();it++) {
			DataNodeGui * gui = (*it)->internalData().get<BaseNodeGui,DataNodeGui>();

            if (! gui) {
                gui = new DataNodeGui(*it);
                (*it)->internalData().set<BaseNodeGui>(gui);
            }

            gui->draw(this);
        }

        for (auto it=fw->getContext()->getTasks().cbegin();it!=fw->getContext()->getTasks().cend();it++) {
			NodeTaskGui * gui = (*it)->internalData().get<BaseNodeGui,NodeTaskGui>();

            if (! gui) {
                gui = new NodeTaskGui(*it);
                (*it)->internalData().set<BaseNodeGui>(gui);
            }

            gui->draw(this);
        }

        for (auto it=fw->getContext()->getTasks().cbegin();it!=fw->getContext()->getTasks().cend();it++) {
			NodeTaskGui * gui = (*it)->internalData().get<BaseNodeGui,NodeTaskGui>();
            if (gui) gui->draw_links(this);
        }

        mouseClickPorts(fw);
        mouseDoubleClick(fw);
        menuDelete(fw);
        contextMenu(fw);
        showTaskInsights(fw);





        ed::End();
        processActions(fw);

        //Report the selected nodes to Flow view
        for(auto data : core::Context::getRootContext()->getData())
        {
            BaseNodeGui* nodeGui = data->internalData().get<BaseNodeGui>();
            if(nodeGui)
                selectedNodes[data] = ed::IsNodeSelected(nodeGui->getId());
        }
        for(auto task : core::Context::getRootContext()->getTasks())
        {
            BaseNodeGui* nodeGui = task->internalData().get<BaseNodeGui>();
            if(nodeGui)
                selectedNodes[task] = ed::IsNodeSelected(nodeGui->getId());
        }


		core::helper::AdvancedTimer::stepEnd("Node view");

    }

    void processActions(FlowView * fw) {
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

	float & getAlpha() { return m_alpha; }

	float & getResizePadding() { return m_resize_padding; }
	ax::NodeEditor::EditorContext * getEditor() { return m_Editor; }

private:
    GuiPinData * m_startLinkPin;
    GuiPinData * m_endLinkPin;

    ax::NodeEditor::EditorContext* m_Editor;

    char buffer[128];
	float m_alpha;
	float m_resize_padding;
};

}
