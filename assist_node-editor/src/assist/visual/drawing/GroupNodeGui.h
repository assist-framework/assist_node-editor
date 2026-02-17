#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/node-editor.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>

namespace assist::visual {

class GroupNodePinGui;

class GroupNodeGui : public BaseNodeGui {
public:

    typedef std::shared_ptr<GroupNodeGui> SPtr;
    typedef std::weak_ptr<GroupNodeGui> WPtr;

    Params<std::string> p_name;
    Params<bool> p_expanded;

    GroupNodeGui();

    virtual ~GroupNodeGui();

    void draw(NodeView * fw) override;

    Vec4f getColor(NodeView * fw);

    float drawHeader(float size) override;

    void get_links(std::vector<LinkGui*> & links) override;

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

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode *> & /*parentMap*/) override {}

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

    GroupNodeGui * can_group(const std::string & cid, ax::NodeEditor::NodeId id,  NodeView * fw);

    size_t getGroupId() const { return m_group_id; }

    void fit_size_to_childs(NodeView *fw);

    inline void renderWidget(int /*tabs_y*/, NodeView * /*fw*/) override {}

    void setGroup(NodeView * fw, const std::set<BaseNodeGui*> & selectedNodes);

    bool hasChild(BaseNodeGui * gui) {
        return gui->getGroup() == getGroupId();
    }

    void ungroup(NodeView * fw, BaseNodeGui * gui) {
        gui->clearGroup();
        fit_size_to_childs(fw);
    }

    // void update_pins(std::vector<LinkGui*> const& links);

    std::set<BaseNodeGui *> getChilds() const;

    void setId(size_t id) { m_group_id = id; }

    void gather_sockets(std::vector<BaseSocket*> & sockets) const override;

    void update_links(std::vector<LinkGui*> & links);

    const std::type_info & getOwnerType() { return typeid(*this); }

private:
    size_t m_group_id;
    ed::NodeId m_ID;
    std::shared_ptr<GroupNodePinGui> m_groups_pin;

    class PinExpandedGroup : public NodeActionGui {
    public:

        PinExpandedGroup()
        : m_id(this) {}

        void dragAction(NodeView * /*fw*/) override {}

        void resizeAction(NodeView * /*fw*/) override {}

        void menuAction(NodeView * /*fw*/) override {}

        void doubleClickAction(NodeView * /*fw*/) override {}

        void showInsight(std::chrono::system_clock::time_point &/*beginHooverTime*/, void *&/*hoover*/) override {}

        void drawTreeMenu(NodeView * /*fw*/) override {}

        ed::NodeId getId() const override { return m_id; }

    private:
        ed::NodeId m_id;
    };

    PinExpandedGroup m_input;
    PinExpandedGroup m_output;
};

}

