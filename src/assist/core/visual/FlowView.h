#pragma once

#include <memory>
#include <vector>
#include <functional>
#include <memory>
#include <list>

#include <assist/core/Context.h>
#include <assist/core/model/Links.h>
#include <external_imgui-node-editor.h>
#include <assist/core/visual/drawing/PinGui.h>
#include <assist/core/visual/drawing/CommentGui.h>
#include <assist/core/visual/ImGuiWindow.h>
#include <assist/core/type/vector.h>
#include <assist/core/visual/Utils.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>
#include "imgui_extra_math.h"
#include "imgui_extra_math.inl"




namespace assist::visual {



class FlowView : public ImGuiMainWindow::WindowFrame {
public:

    FlowView(core::Context * fc);

    virtual ~FlowView();

    void imgui_frame(ImGuiMainWindow *);

	void testKeys();

//    void validateConnection(GuiPinData * src, GuiPinData * dst);

//    std::set<std::shared_ptr<CommentGui> > & getComments() { return m_comments; }

//    std::set<std::shared_ptr<Connection> > & getConnections() { return m_connections; }

//    std::unordered_map<assist::core::BaseNode*,std::shared_ptr<BaseNodeGui> > & getComponents() { return m_nodes; }

    void save(const std::string & filename);

    void load(const std::string & filename);

    float & getAlpha() { return m_alpha; }

    float & getResizePadding() { return m_resize_padding; }

    ax::NodeEditor::EditorContext* getEditor() { return m_Editor; }

	core::Context * getContext() { return m_context; }

    const std::vector<ed::NodeId> & selectedNodes() { return m_selectedNodes; }


private:

//    BaseNodeGui * createGuiItem(core::BaseNode * node);

	core::Context * m_context;
    ax::NodeEditor::EditorContext* m_Editor;
    std::vector<std::unique_ptr<GuiItem>> m_gui_items;

	std::shared_ptr<GuiItem> m_NodeView;
	std::shared_ptr<GuiItem> m_ContextInspector;

    float m_alpha;
    float m_resize_padding;

    std::vector<ed::NodeId> m_selectedNodes;
    std::vector<ed::NodeId> m_copiedNodes;
//    std::vector<ed::LinkId> m_selectedLinks;

//    std::set<std::shared_ptr<CommentGui> > m_comments;
//    std::set<std::shared_ptr<Connection> > m_connections;
//    std::unordered_map<assist::core::BaseNode*,std::shared_ptr<BaseNodeGui> > m_nodes;
};

}

