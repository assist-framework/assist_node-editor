#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/NodeView.h>
#include <ros2/flow/visual/LeftPane.h>
#include <ros2/flow/visual/RightPane.h>
#include <ros2/flow/visual/MenuBar.h>
#include <ros2/flow/visual/drawing/Connection.h>

namespace ros2::flow::visual {

FlowView::FlowView(Context * fc)
: m_context(fc) {
    m_Editor = ed::CreateEditor(NULL);
    ed::SetCurrentEditor(m_Editor);

//    s_HeaderBackground = Application_LoadTexture("Data/BlueprintBackground.png");
//    s_SaveIcon         = Application_LoadTexture("Data/ic_save_white_24dp.png");
//    s_RestoreIcon      = Application_LoadTexture("Data/ic_restore_white_24dp.png");


//    //auto& io = ImGui::GetIO();


    m_gui_items.push_back(std::unique_ptr<GuiItem>(new MenuBar()));
    m_gui_items.push_back(std::unique_ptr<GuiItem>(new LeftPane()));
    m_gui_items.push_back(std::unique_ptr<GuiItem>(new RightPane()));
    m_gui_items.push_back(std::unique_ptr<GuiItem>(new NodeView()));
//    m_gui_items.push_back(std::unique_ptr<GuiItem>(new MenuClick()));


    float w = 800;
    m_leftPaneWidth_1  = w*0.25;
    m_rightPaneWidth_1 = w*0.5;
    m_leftPaneWidth_2 = w*0.5;
    m_rightPaneWidth_2 = w*0.25;

    m_alpha = 0.95;

//    m_contextNodeId      = 0;
//    m_contextLinkId      = 0;
//    m_contextPinId       = 0;
//    m_createNewNode  = false;

    m_center_width = 0;


}

FlowView::~FlowView() {
    if (m_Editor)
    {
        ed::DestroyEditor(m_Editor);
        m_Editor = nullptr;
    }
}

BaseNodeGui * FlowView::createGuiItem(flow::BaseNode * node) {
    if (TaskNode* tn = dynamic_cast<TaskNode*>(node)) {
        return new NodeTaskGui(tn);
    } else if (BaseDataNode * dn = dynamic_cast<BaseDataNode*>(node)) {
        return new DataNodeGui(dn);
    }

    return NULL;
}

void FlowView::validateConnection(GuiPinData * src, GuiPinData * dst) {
    if (src == NULL) return;
    if (dst == NULL) return;

    for (auto it=m_connections.cbegin();it!=m_connections.cend();it++) {
        Connection::SPtr c = *it;

        if ((c->getInput() == src && c->getOutput() == dst) ||
            (c->getInput() == dst && c->getOutput() == src)) {

            c->validate();

            return;
        }
    }

    m_connections.insert(Connection::SPtr(new Connection(src,dst)));
}

void FlowView::frame() {    
    ed::SetCurrentEditor(m_Editor);

    //first we invalidate all connections
    for (auto it=m_connections.cbegin();it!=m_connections.cend();it++) {
        (*it)->invalidate();
    }

    //synchronize objects before drawing anything
    for (auto it=m_context->getObjects().cbegin();it!=m_context->getObjects().cend();it++) {
        if (m_nodes.find(*it)==m_nodes.cend()) {
            m_nodes[*it] = std::shared_ptr<BaseNodeGui>(createGuiItem(*it));
        }
    }

    //we erase deleted object and we validate the connections
    for (auto it=m_nodes.cbegin();it!=m_nodes.cend();) {
        if (m_context->getObjects().find(it->first) == m_context->getObjects().cend()) {
            m_nodes.erase(it++);
        } else {
            it->second->validateConnections(this); //we validate all active connections
            ++it;
        }
    }

    //now we delete unused connections
    for (auto it=m_connections.cbegin();it!=m_connections.cend();) {
        if ((*it)->isValid()) ++it;
        else m_connections.erase(it++);
    }

    m_selectedNodes.resize(ed::GetSelectedObjectCount());
//    m_selectedLinks.resize(ed::GetSelectedObjectCount());

    int nodeCount = ed::GetSelectedNodes(m_selectedNodes.data(), static_cast<int>(m_selectedNodes.size()));
//    int linkCount = ed::GetSelectedLinks(m_selectedLinks.data(), static_cast<int>(m_selectedLinks.size()));

    m_selectedNodes.resize(nodeCount);
//    m_selectedLinks.resize(linkCount);

    for (unsigned i=0;i<m_gui_items.size();i++)
        m_gui_items[i]->draw(this);

    double y = ImGui::GetWindowSize().y-20;
    ImGui::SetCursorPos(ImVec2(10,y));

//    if (ImGui::BeginMainMenuBar()) {
        ImGuiIO& io = ImGui::GetIO();
        ImGui::Text("FPS: %.2f (%.2gms)", io.Framerate, io.Framerate ? 1000.0f / io.Framerate : 0.0f);

//        ImGui::EndMainMenuBar();
//    }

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
