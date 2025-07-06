#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/PinGui.h>
#include <assist/visual/node-editor.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>

namespace assist::visual {

class GroupNodeGui : public BaseNodeGui {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<GroupNodeGui> SPtr;
    typedef std::weak_ptr<GroupNodeGui> WPtr;

    Params<std::string> p_name;
    Params<bool> p_expanded;

    GroupNodeGui()
    : p_name(initParams(&p_name,std::string("group"),"name",""))
    , p_expanded(initParams(&p_expanded,false,"expanded",""))
    , m_ID(this)
    {}

    virtual ~GroupNodeGui() { }

    void draw(NodeView * fw) override;

    Vec4f getColor(NodeView * fw);

    float drawHeader(float size) override;

    void drawPins(NodeView * fw,float sz);

    void update_links() override {}

    void draw_links(NodeView * ) override;

    void dragAction(NodeView * /*fw*/) override;

    void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void show_nodes(NodeView * fw);

    bool isExpanded() const { return p_expanded.getValue(); }

    void drawTreeMenu(NodeView * fw) override;

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override;

    const char * getName() override { return p_name.getValue().c_str(); }

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * /*fw*/) override { return NULL; }

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode::SPtr> & /*parentMap*/) override {}

    inline bool isInContext(const std::string & cid) const {
        if (cid.empty()) return true;

        auto it=m_params.find(cid);
        return it!=m_params.cend();
    }

    void group() { p_expanded.setValue(false); }

    void expand() { p_expanded.setValue(true); }

    inline ed::NodeId getId() const override{ return m_ID; }

    void translate(const std::string & cid,const Vec2d & t) override;

    void resize(const std::string & cid,double w,double h) {
        if (w<m_header_size[0]) w = m_header_size[0];
        if (h<m_header_size[1]) h = m_header_size[1];

        m_params[cid].size = Vec2d(w,h);
    }

    void resize(const std::string & cid,ImVec2 size) {
        resize(cid,size.x,size.y);
    }

    void draw_resize(NodeView * fw);

    GroupNodeGui * can_group(const std::string & cid, ax::NodeEditor::NodeId id,  NodeView * fw) {
        if (! isInContext(cid)) return NULL;
        if (getId() == id) return NULL;

        auto pos = ed::ScreenToCanvas(ImGui::GetMousePos());
        auto g_pos = ed::GetNodePosition(getId());
        auto g_sz = ed::GetNodeSize(getId());

        if (pos[0]<g_pos.x) return NULL;
        if (pos[0]>g_pos.x+g_sz.x) return NULL;
        if (pos[1]<g_pos.y) return NULL;
        if (pos[1]>g_pos.y+g_sz.y) return NULL;

        auto c = getChilds();
        for (auto it=c.cbegin();it!=c.cend();it++) {
            if (GroupNodeGui * g = dynamic_cast<GroupNodeGui*>(*it)) {
                auto res = g->can_group(cid,id,fw);
                if (res) return res;
            }
        }

        return this;
    }

    size_t getGroupId() { return m_ID.Get(); }

    void fit_size_to_childs(NodeView *fw);

    inline void renderWidget(int /*tabs_y*/, NodeView * /*fw*/) override {}

    void setGroup(NodeView * fw, const std::set<BaseNodeGui*> & selectedNodes) {
        for (auto it = selectedNodes.cbegin();it!=selectedNodes.cend();it++) {
            BaseNodeGui* gui = (*it);
            gui->p_group.setValue(getGroupId());
        }
        fit_size_to_childs(fw);
    }

    bool hasChild(BaseNodeGui * gui) {
        return gui->p_group.getValue() == getGroupId();
    }

    void ungroup(NodeView * fw, BaseNodeGui * gui) {
        gui->p_group.setValue(0);
        fit_size_to_childs(fw);
    }

    float drawGroupedPins(NodeView * fw, double sz_x) override;

    std::vector<BaseNodeGui *> getChilds();

private:
    ed::NodeId m_ID;

};

}

