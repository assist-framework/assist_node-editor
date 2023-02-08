#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/NodeView.h>
#include <ros2/flow/visual/LeftPane.h>
#include <ros2/flow/visual/MenuBar.h>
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

	ros2::flow::visual::CustomViewPluginMethods drawFunc = [a = m_NodeView](FlowView* ctx ) -> void {
		a->draw(ctx);	};

	ros2::flow::visual::CustomViewPluginMethods func = [a = m_NodeView,drawFunc](FlowView* ctx ) -> void {

		ctx->addMainGuiItem(std::string("Node view"),drawFunc);
	};

	flow::Context::getRootContext()->internalData().get_or_create<ros2::flow::visual::MainViewDrawingContainer>()->addCustomMethod(std::string("Node view"),func);
	addMainGuiItem(std::string("Node view"),drawFunc);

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

//BaseNodeGui * FlowView::createGuiItem(flow::BaseNode * node) {
//    if (TaskNode* tn = dynamic_cast<TaskNode*>(node)) {
//        return new NodeTaskGui(tn);
//    } else if (BaseDataNode * dn = dynamic_cast<BaseDataNode*>(node)) {
//        return new DataNodeGui(dn);
//    }

//    return NULL;
//}

//void FlowView::validateConnection(GuiPinData * src, GuiPinData * dst) {
//    if (src == NULL) return;
//    if (dst == NULL) return;

//    for (auto it=m_connections.cbegin();it!=m_connections.cend();it++) {
//        Connection::SPtr c = *it;

//        if ((c->getInput() == src && c->getOutput() == dst) ||
//            (c->getInput() == dst && c->getOutput() == src)) {

//            c->validate();

//            return;
//        }
//    }

//    m_connections.insert(Connection::SPtr(new Connection(src,dst)));
//}

void FlowView::addMainGuiItem(std::string s,CustomViewPluginMethods m)
{
	m_main_gui_items.insert(std::make_pair(s,std::make_pair(m,true)));
}

void FlowView::imgui_frame(ImGuiMainWindow *) {
	ed::SetCurrentEditor(m_Editor);

    m_selectedNodes.resize(ed::GetSelectedObjectCount());

    int nodeCount = ed::GetSelectedNodes(m_selectedNodes.data(), static_cast<int>(m_selectedNodes.size()));

    m_selectedNodes.resize(nodeCount);



	for (unsigned i=0;i<m_gui_items.size();i++)
	{
		LeftPane * LPP;
		if(LPP = dynamic_cast<LeftPane*>(m_gui_items[i].get()))
			LPP->draw(this,!m_main_gui_items.empty());
		else
			m_gui_items[i]->draw(this);

	}


	auto mainViewID = ImGui::GetID("Main view");
	ImGui::PushID(mainViewID);


	auto availableContentSize = ImGui::GetContentRegionAvail();
	ImGui::BeginChild("Selection", availableContentSize,true,ImGuiWindowFlags_MenuBar );
	ImGui::BeginTabBar("MainTabBar");


	std::list<std::string > m_objectToDelete;

	for (auto it = m_main_gui_items.begin(); it != m_main_gui_items.end(); ++it )
	{
		if(it->second.second)
		{
			if(ImGui::BeginTabItem(it->first.c_str(),&(it->second.second)))
			{
				it->second.first(this);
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
		std::unordered_map<std::string,std::pair<CustomViewPluginMethods, bool> >::iterator f_it;
		if((f_it = m_main_gui_items.find((*it)))!=m_main_gui_items.end())
		{
			m_main_gui_items.erase(f_it);
		}
	}



	for (auto it = getContext()->internalData().cbegin(); it != getContext()->internalData().cend(); ++it)
	{
		GuiInternalData * GuiID;
		if(GuiID = dynamic_cast<GuiInternalData*>(it->second.get()))
		{
			GuiID->draw(getContext());
		}
	}

}

void FlowView::save(const std::string & filename) {
    for (unsigned i=0;i<m_gui_items.size();i++)
        m_gui_items[i]->save(filename,this);

}

void FlowView::load(const std::string & filename) {
    for (unsigned i=0;i<m_gui_items.size();i++)
        m_gui_items[i]->load(filename,this);
}


}
