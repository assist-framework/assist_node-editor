#pragma once

#include <memory>
#include <vector>
#include <functional>
#include <memory>
#include <list>

#include <ros2/flow/Context.h>
#include <ros2/flow/model/Links.h>
#include <external_imgui-node-editor.h>
#include <ros2/flow/visual/drawing/PinGui.h>
#include <ros2/flow/visual/drawing/CommentGui.h>
#include <imgui_node_editor.h>
#include <ros2/flow/visual/ImGuiWindow.h>
#include <imgui_node_editor_internal.h>
#include "imgui_extra_math.h"
#include "imgui_extra_math.inl"



std::istream& operator>>(std::istream& in ,ImRect& cam);
std::ostream& operator<<(std::ostream& out ,const ImRect& cam);


namespace ros2::flow::visual {


namespace ed = ax::NodeEditor;

class FlowView;

typedef typename std::function<void(Context *)> CustomContextPluginMethods;
typedef typename std::function<void(FlowView *)> CustomViewPluginMethods;



class GuiItem : public InternalDataWithParams {
public:

    virtual void draw(FlowView *) = 0;

    virtual void save(const std::string & , FlowView *) {}

    virtual void load(const std::string & , FlowView *) {}

};

class MainGuiItem : public GuiItem {
public:

    virtual void draw(FlowView *) = 0;

	virtual std::string getName() = 0;

};

class GuiLocation : public InternalDataWithParams
{
public:
	Params<ImRect> d_viewLocation;

	GuiLocation()
	: d_viewLocation(initParams(&d_viewLocation,"viewLocation","view location"))
	, hasBeenApplied(false)
	{}

	bool applySavedLocationIfFirstTime(ax::NodeEditor::Detail::EditorContext* editor)
	{
		static int nbCalls = 0;
		if(nbCalls<4) //Don't ask me why, but node editor doesn't take NavigateTo command into account the 4 first times
		{
			++nbCalls;
			editor->NavigateTo(d_viewLocation.getValue(), true, 0.0f);

			return false;
		}
		return true;

	}

	bool hasBeenApplied;

};


class FlowView : public ImGuiMainWindow::WindowFrame {
public:

    FlowView(Context * fc);

    virtual ~FlowView();

    void imgui_frame(ImGuiMainWindow *);

//    void validateConnection(GuiPinData * src, GuiPinData * dst);

//    std::set<std::shared_ptr<CommentGui> > & getComments() { return m_comments; }

//    std::set<std::shared_ptr<Connection> > & getConnections() { return m_connections; }

//    std::unordered_map<ros2::flow::BaseNode*,std::shared_ptr<BaseNodeGui> > & getComponents() { return m_nodes; }

    void save(const std::string & filename);

    void load(const std::string & filename);

    float & getAlpha() { return m_alpha; }

    float & getResizePadding() { return m_resize_padding; }

    ax::NodeEditor::EditorContext* getEditor() { return m_Editor; }

    Context * getContext() { return m_context; }

    const std::vector<ed::NodeId> & selectedNodes() { return m_selectedNodes; }

	void addMainGuiItem(std::string,CustomViewPluginMethods);

private:

//    BaseNodeGui * createGuiItem(flow::BaseNode * node);

    Context * m_context;
    ax::NodeEditor::EditorContext* m_Editor;
    std::vector<std::unique_ptr<GuiItem>> m_gui_items;

	std::shared_ptr<MainGuiItem> m_NodeView;
	std::unordered_map<std::string,std::pair<CustomViewPluginMethods, bool> >  m_main_gui_items;

    float m_alpha;
    float m_resize_padding;

    std::vector<ed::NodeId> m_selectedNodes;
//    std::vector<ed::LinkId> m_selectedLinks;

//    std::set<std::shared_ptr<CommentGui> > m_comments;
//    std::set<std::shared_ptr<Connection> > m_connections;
//    std::unordered_map<ros2::flow::BaseNode*,std::shared_ptr<BaseNodeGui> > m_nodes;
};

}

