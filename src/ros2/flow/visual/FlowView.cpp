#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/NodeView.h>
#include <ros2/flow/visual/LeftPane.h>
#include <ros2/flow/visual/MenuBar.h>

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
    m_gui_items.push_back(std::unique_ptr<GuiItem>(new NodeView()));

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

void FlowView::imgui_frame(ImGuiMainWindow *) {
    ed::SetCurrentEditor(m_Editor);

//    //first we invalidate all connections
//    for (auto it=m_connections.cbegin();it!=m_connections.cend();it++) {
//        (*it)->invalidate();
//    }

//    //synchronize objects before drawing anything
//    for (auto it=m_context->getObjects().cbegin();it!=m_context->getObjects().cend();it++) {
//        if (m_nodes.find(*it)==m_nodes.cend()) {
//            BaseNodeGui * gui = createGuiItem(*it);

//            if (gui)
//                m_nodes[*it] = std::shared_ptr<BaseNodeGui>(gui);
//        }
//    }

//    //we erase deleted object and we validate the connections
//    for (auto it=m_nodes.cbegin();it!=m_nodes.cend();) {
//        if (m_context->getObjects().find(it->first) == m_context->getObjects().cend()) {
//            m_nodes.erase(it++);
//        } else {
//            it->second->validateConnections(this); //we validate all active connections

//            ++it;
//        }
//    }

//    //now we delete unused connections
//    for (auto it=m_connections.cbegin();it!=m_connections.cend();) {
//        if ((*it)->isValid()) ++it;
//        else m_connections.erase(it++);
//    }

    m_selectedNodes.resize(ed::GetSelectedObjectCount());
//    m_selectedLinks.resize(ed::GetSelectedObjectCount());

    int nodeCount = ed::GetSelectedNodes(m_selectedNodes.data(), static_cast<int>(m_selectedNodes.size()));
//    int linkCount = ed::GetSelectedLinks(m_selectedLinks.data(), static_cast<int>(m_selectedLinks.size()));

    m_selectedNodes.resize(nodeCount);
//    m_selectedLinks.resize(linkCount);

    for (unsigned i=0;i<m_gui_items.size();i++)
        m_gui_items[i]->draw(this);


	getContext()->internalData().get_or_create<GuiLocation>()->applySavedLocationIfFirstTime(reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(m_Editor));
	getContext()->internalData().get_or_create<GuiLocation>()->d_viewLocation.setValue(reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(m_Editor)->GetViewRect());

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
