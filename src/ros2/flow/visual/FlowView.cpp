#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/visual/NodeView.h>
#include <ros2/flow/visual/LeftPane.h>
#include <ros2/flow/visual/RightPane.h>
#include <ros2/flow/visual/MenuClick.h>
#include <ros2/flow/visual/MenuBar.h>

namespace ros2::flow::visual {

FlowView::FlowView(Context * fc)
: m_context(fc) {
    ed::Config config;

//    config.SettingsFile = "Blueprints.json";

//    config.LoadNodeSettings = [](ed::NodeId nodeId, char* data, void* userPointer) -> size_t
//    {
//        auto node = FindNode(nodeId);
//        if (!node)
//            return 0;

//        if (data != nullptr)
//            memcpy(data, node->State.data(), node->State.size());
//        return node->State.size();
//    };

//    config.SaveNodeSettings = [](ed::NodeId nodeId, const char* data, size_t size, ed::SaveReasonFlags reason, void* userPointer) -> bool
//    {
//        auto node = FindNode(nodeId);
//        if (!node)
//            return false;

//        node->State.assign(data, size);

//        TouchNode(nodeId);

//        return true;
//    };

    m_Editor = ed::CreateEditor(&config);
    ed::SetCurrentEditor(m_Editor);

//    s_HeaderBackground = Application_LoadTexture("Data/BlueprintBackground.png");
//    s_SaveIcon         = Application_LoadTexture("Data/ic_save_white_24dp.png");
//    s_RestoreIcon      = Application_LoadTexture("Data/ic_restore_white_24dp.png");


//    //auto& io = ImGui::GetIO();


    m_gui_items.push_back(std::unique_ptr<GuiItem>(new MenuBar()));
    m_gui_items.push_back(std::unique_ptr<GuiItem>(new LeftPane()));
    m_gui_items.push_back(std::unique_ptr<GuiItem>(new RightPane()));
    m_gui_items.push_back(std::unique_ptr<GuiItem>(new NodeView()));
    m_gui_items.push_back(std::unique_ptr<GuiItem>(new MenuClick()));


    float w = 800;
    m_leftPaneWidth_1  = w*0.25;
    m_rightPaneWidth_1 = w*0.5;
    m_leftPaneWidth_2 = w*0.5;
    m_rightPaneWidth_2 = w*0.25;

    Alpha = 0.95;

//    m_contextNodeId      = 0;
//    m_contextLinkId      = 0;
//    m_contextPinId       = 0;
//    m_createNewNode  = false;

    m_center_width = 0;

    m_startLinkPin = NULL;
    m_endLinkPin = NULL;
}

FlowView::~FlowView() {
    if (m_Editor)
    {
        ed::DestroyEditor(m_Editor);
        m_Editor = nullptr;
    }
}

void FlowView::frame() {
    ed::SetCurrentEditor(m_Editor);

    m_selectedNodes.resize(ed::GetSelectedObjectCount());
    m_selectedLinks.resize(ed::GetSelectedObjectCount());

    int nodeCount = ed::GetSelectedNodes(m_selectedNodes.data(), static_cast<int>(m_selectedNodes.size()));
    int linkCount = ed::GetSelectedLinks(m_selectedLinks.data(), static_cast<int>(m_selectedLinks.size()));

    m_selectedNodes.resize(nodeCount);
    m_selectedLinks.resize(linkCount);

    for (unsigned i=0;i<m_gui_items.size();i++)
        m_gui_items[i]->draw(this);

    ed::End();
}

}
