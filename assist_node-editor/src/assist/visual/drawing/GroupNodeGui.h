#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/node-editor.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>

namespace assist::visual {

class GroupExportedNode;

class GroupNodeGui : public BaseNodeGui, public ExpandableNodeGui {
public:

    typedef std::shared_ptr<GroupNodeGui> SPtr;
    typedef std::weak_ptr<GroupNodeGui> WPtr;

    Params<std::string> p_name;

    GroupNodeGui();

    virtual ~GroupNodeGui();

    void do_draw(NodeView * fw) override;

    Vec4f getColor(NodeView * fw);

    float drawHeader(float size) override;

    void get_links(std::vector<LinkGui*> & ) override {}

    void resizeAction(NodeView * /*fw*/) override {}

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void show_nodes(NodeView * fw);

    void drawTreeMenu(NodeView * fw) override;

    const char * getName() override { return p_name.getValue().c_str(); }

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * /*fw*/) override { return NULL; }

    inline bool isInContext(const std::string & cid) const {
        if (cid.empty()) return true;

        auto it=m_params.find(cid);
        return it!=m_params.cend();
    }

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

    const std::set<BaseNodeGui *> & getChilds() const;

    void setId(size_t id) { m_group_id = id; }

    void gather_sockets(std::vector<BaseSocket*> & ) const override {}

    const std::type_info & getOwnerType() override { return typeid(*this); }

    void addChild(BaseNodeGui * gui) { m_childs.insert(gui); }

    void clear_childs() { m_childs.clear(); }

private:
    size_t m_group_id;
    ed::NodeId m_ID;
    std::set<BaseNodeGui*> m_childs;

    void draw_external_pins(NodeView * );

    // ==========================================
    // Multiplexer system
    // ==========================================

    enum class MuxKind
    {
       LINK_IN,
       LINK_OUT,
       SIGNAL_IN,
       SIGNAL_OUT
    };

    struct Multiplexer
    {
       size_t id;
       MuxKind kind;
       std::string name;
       std::set<BaseSocket*> sockets;
    };

    // Exported pins
    std::unordered_map<BaseSocket*, std::shared_ptr<GroupExportedNode> > m_exported_inputs;
    std::unordered_map<BaseSocket*, std::shared_ptr<GroupExportedNode> > m_exported_outputs;

    // Multiplexers
    std::vector<Multiplexer> m_multiplexers;
    size_t m_next_mux_id = 1;
    std::set<BaseSocket*> m_selection_multiplexer;

    // Helpers
    Multiplexer* findMultiplexer(BaseSocket* s);
    bool canBeMultiplex(BaseSocket* s);
    MuxKind getMuxKind(BaseSocket* s);
    std::vector<BaseSocket*> getFreeMultiplexableSockets();
    std::map<GroupNodeGui::MuxKind, std::vector<BaseSocket*>> groupFreeSockets();
    bool nameExists(const std::string& name) const;
    std::string makeUniqueName(const std::string& base) const;
    std::string getExportedName(BaseSocket* s) const;
    std::vector<BaseSocket*> getSocketsOfType(MuxKind kind);
    void drawExportedFakeNodes(NodeView* fw);


};

}

