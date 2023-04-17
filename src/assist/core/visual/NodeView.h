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

    std::string toLower(const std::string & str) {
        std::locale loc;
        std::string res = str;

        for (unsigned i=0;i<str.size();i++)
            res[i] = std::tolower(str[i],loc);

        return res;
    }

    std::map<std::string,std::map<std::string,std::map<std::string,assist::core::ClassEntry> > > getFactoryMap(const std::string & buffer) {
        std::string filter = toLower(buffer);

        auto & entries = core::ObjectFactory::getInstance()->getEntries();
        std::map<std::string,std::map<std::string,std::map<std::string,assist::core::ClassEntry> > > mapfactory;

        for (auto it=entries.cbegin();it!=entries.cend();it++) {
            for (auto it2=it->second.cbegin();it2!=it->second.cend();it2++) {
                const core::ClassEntry & entry = it2->second;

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
                                    assist::core::ClassEntry> > >  mapfactory = getFactoryMap(std::string(buffer));

            for (auto it = mapfactory.cbegin();it!=mapfactory.cend();it++) {
                if (it->second.empty()) continue;

                if (ImGui::BeginMenu(it->first.c_str()))
				{

                    for (auto it2=it->second.cbegin();it2!=it->second.cend();it2++) {

                        if ((it2->second.size()==1) && (it2->second.cbegin()->second._classname!=std::string("DataNode"))) {
                            core::ClassEntry entry = it2->second.cbegin()->second;

                            if (ImGui::MenuItem(entry._classname.c_str())) {

								core::BaseNode * node = fw->getContext()->createObject(entry);

                                core::TaskNode * taskNode;// = dynamic_cast<core::TaskNode*>(node) ;
                                core::BaseDataNode * dataNode;// = dynamic_cast<core::BaseDataNode*>(node);
                                if((taskNode = dynamic_cast<core::TaskNode*>(node))) //If it's a task
                                {
                                    NodeTaskGui* gui = new NodeTaskGui(taskNode);
                                    gui->setPosition(openPopupPosition.x,openPopupPosition.y);
                                    taskNode->internalData().set<BaseNodeGui>(gui);
                                }
                                else if ((dataNode = dynamic_cast<core::BaseDataNode*>(node)))
                                {
                                    DataNodeGui* gui = new DataNodeGui(dataNode);
                                    gui->setPosition(openPopupPosition.x,openPopupPosition.y);
                                    dataNode->internalData().set<BaseNodeGui>(gui);
                                }
                            }
                        } else {
                            if (ImGui::BeginMenu(it2->first.c_str())) {
                                for (auto it3=it2->second.cbegin();it3!=it2->second.cend();it3++) {
                                    core::ClassEntry entry = it3->second;
                                    if (ImGui::MenuItem(entry._templateName.c_str()))
									{
                                        core::BaseNode * node = fw->getContext()->createObject(entry);

                                        core::TaskNode * taskNode;// = dynamic_cast<core::TaskNode*>(node) ;
                                        core::BaseDataNode * dataNode;// = dynamic_cast<core::BaseDataNode*>(node);

                                        if ((taskNode = dynamic_cast<core::TaskNode*>(node))) //If it's a task
                                        {
                                            NodeTaskGui* gui = new NodeTaskGui(taskNode);
                                            gui->setPosition(openPopupPosition.x,openPopupPosition.y);
                                            taskNode->internalData().set<BaseNodeGui>(gui);
                                        }
                                        else if ((dataNode = dynamic_cast<core::BaseDataNode*>(node)))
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
        menuDelete(fw);
        contextMenu(fw);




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

    void processActions(FlowView * /*fw*/) {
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
        } /*else if (ax::NodeEditor::Detail::SelectAction * a = action->AsSelect()) {
            for (unsigned i=0;i<a->m_CandidateObjects.size();i++) {
                auto obj = a->m_CandidateObjects[i]->ID().AsPointer<BaseNodeGui>();
                obj->selectAction(fw);
            }
        }*/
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
