#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/NodeView.h>
#include <ros2/flow/visual/LeftPane.h>
#include <ros2/flow/visual/MenuBar.h>
#include <ros2/flow/visual/drawing/DataNodeGui.h>
#include <ros2/flow/visual/drawing/NodeTaskGui.h>
#include <ros2/flow/helper/NameDecoder.h>

std::istream& operator>>(std::istream& in ,ImRect& cam)
{
	double mx,my,Mx,My;
	in >> mx;
	in >> my;
	in >> Mx;
	in >> My;
	cam = ImRect(mx,my,Mx,My);
	return in;
}

std::ostream& operator<<(std::ostream& out ,const ImRect& cam)
{
	return out<<cam.Min.x<<" "<<cam.Min.y<<" "<<cam.Max.x<<" "<<cam.Max.y;
}


namespace ros2::flow::visual {

MainGuiItem::~MainGuiItem() noexcept
{
	flow::Context::getRootContext()->internalData().get_or_create<MainViewDrawingContainer>()->delPotentialObject(this);
}


FlowView::FlowView(Context * fc)
: m_context(fc) {
    m_Editor = ed::CreateEditor(NULL);
    ed::SetCurrentEditor(m_Editor);
//	reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(m_Editor)->NavigateTo()

//    s_HeaderBackground = Application_LoadTexture("Data/BlueprintBackground.png");
//    s_SaveIcon         = Application_LoadTexture("Data/ic_save_white_24dp.png");
//    s_RestoreIcon      = Application_LoadTexture("Data/ic_restore_white_24dp.png");

//	m_NavigateAction.m_Scroll;
//	m_NavigateAction.m_Zoom;
//	m_NavigateAction.m_VisibleRect;
//    //auto& io = ImGui::GetIO();


    m_gui_items.push_back(std::unique_ptr<GuiItem>(new MenuBar()));
    m_gui_items.push_back(std::unique_ptr<GuiItem>(new LeftPane()));
	m_NodeView = std::shared_ptr<NodeView>(new NodeView());


	flow::Context::getRootContext()->internalData().get_or_create<ros2::flow::visual::MainViewDrawingContainer>()->addPotentialObject(m_NodeView.get(),std::string("Node view"));

	if(getContext()->empty())
		flow::Context::getRootContext()->internalData().get_or_create<ros2::flow::visual::MainViewDrawingContainer>()->drawPotentialObject(m_NodeView.get());

	m_alpha = 0.95;
    m_resize_padding = 2.0;


}

FlowView::~FlowView() {
    if (m_Editor)
    {
        ed::DestroyEditor(m_Editor);
        m_Editor = nullptr;
    }
}

void FlowView::testKeys()
{
	//Save
	if(testCtrl_plus_Key(ImGuiKey_S))
	{
		if (flow::helper::XmlLoader::saveXML(ros2::flow::helper::FileRepository::getScenePath(),getContext())) {
			save(ros2::flow::helper::FileRepository::getScenePath());
		}
	}

	//Ctrl+D
	if(testCtrl_plus_Key(ImGuiKey_D))
	{

		m_copiedNodes = selectedNodes();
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
					flow::utils::getObjectFromName(link->getName(),currPC.second->getInputLinks())->connect(dataParentChildMap[linkedData]);

				BaseDataLinkInOut* linkedInout = dynamic_cast<BaseDataLinkInOut*>(link->getLinked());
				if(linkedInout && (taskParentChildMap.find(linkedInout->getOwner()) != taskParentChildMap.end()))
				{
					flow::utils::getObjectFromName(link->getName(),currPC.second->getInputLinks())->connect(flow::utils::getObjectFromName(linkedInout->getName(),taskParentChildMap[linkedInout->getOwner()]->getInOutputLinks()));
				}

			}
			for(auto & link : currPC.first->getOutputLinks())
			{
				BaseDataNode* linkedData = dynamic_cast<BaseDataNode*>(link->getLinked());
				if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
					flow::utils::getObjectFromName(link->getName(),currPC.second->getOutputLinks())->connect(dataParentChildMap[linkedData]);
			}
			for(auto & link : currPC.first->getInOutputLinks())
			{
				BaseDataNode* linkedData = dynamic_cast<BaseDataNode*>(link->getLinked());
				if(linkedData && (dataParentChildMap.find(linkedData) != dataParentChildMap.end()))
				{
					flow::utils::getObjectFromName(link->getName(),currPC.second->getInOutputLinks())->connect(dataParentChildMap[linkedData]);
					continue;
				}

				BaseDataLinkInOut* linkedInout = dynamic_cast<BaseDataLinkInOut*>(link->getLinked());
				if(linkedInout && (taskParentChildMap.find(linkedInout->getOwner()) != taskParentChildMap.end()))
				{
					flow::utils::getObjectFromName(link->getName(),currPC.second->getInOutputLinks())->connect(flow::utils::getObjectFromName(linkedInout->getName(),taskParentChildMap[linkedInout->getOwner()]->getInOutputLinks()));
				}
			}
		}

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

void FlowView::imgui_frame(ImGuiMainWindow *)
{
	helper::AdvancedTimer::stepBegin("Frame draw");

	ed::SetCurrentEditor(m_Editor);

	//Needs to be after the node editor context for Ctrl+V
	testKeys();

	m_selectedNodes.resize(ed::GetSelectedObjectCount());

    int nodeCount = ed::GetSelectedNodes(m_selectedNodes.data(), static_cast<int>(m_selectedNodes.size()));

    m_selectedNodes.resize(nodeCount);



	for (unsigned i=0;i<m_gui_items.size();i++)
	{
		LeftPane * LPP;
		if(LPP = dynamic_cast<LeftPane*>(m_gui_items[i].get()))
			LPP->draw(this,!flow::Context::getRootContext()->internalData().get_or_create<ros2::flow::visual::MainViewDrawingContainer>()->getDrawnObjects().empty());
		else
			m_gui_items[i]->draw(this);

	}


	auto mainViewID = ImGui::GetID("Main view");
	ImGui::PushID(mainViewID);


	auto availableContentSize = ImGui::GetContentRegionAvail();
	ImGui::BeginChild("Selection", availableContentSize,true,ImGuiWindowFlags_MenuBar );
	ImGui::BeginTabBar("MainTabBar");

	auto * mainViewContainer = flow::Context::getRootContext()->internalData().get_or_create<ros2::flow::visual::MainViewDrawingContainer>();

	auto & main_gui_items = mainViewContainer->getDrawnObjects();
	auto & main_gui_items_names = mainViewContainer->getPotentialObjects();

	std::list<MainGuiItem* > m_objectToDelete;

	for (auto it = main_gui_items.begin(); it != main_gui_items.end(); ++it )
	{
		if(it->second)
		{
			if(ImGui::BeginTabItem(main_gui_items_names.at(it->first).c_str(),&(it->second)))
			{
				it->first->draw(this);
				ImGui::EndTabItem();
			}
		}
		else
			m_objectToDelete.push_back(it->first);
	}

	ImGui::EndTabBar();
	ImGui::EndChild();
	ImGui::PopID();



	for (auto it = m_objectToDelete.begin(); it != m_objectToDelete.end(); ++it )
	{
		mainViewContainer->delDrawnObject(*it);
	}




	for (auto it = getContext()->internalData().cbegin(); it != getContext()->internalData().cend(); ++it)
	{
		GuiInternalData * GuiID;
		if(GuiID = dynamic_cast<GuiInternalData*>(it->second.get()))
		{
			GuiID->draw(getContext());
		}
	}
	helper::AdvancedTimer::stepEnd("Frame draw");

}

void FlowView::save(const std::string & filename) {
    for (unsigned i=0;i<m_gui_items.size();i++)
        m_gui_items[i]->save(filename,this);
	m_NodeView->save(filename,this);

}

void FlowView::load(const std::string & filename) {
    for (unsigned i=0;i<m_gui_items.size();i++)
        m_gui_items[i]->load(filename,this);
}


}
