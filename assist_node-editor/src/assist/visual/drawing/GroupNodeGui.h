#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/node-editor.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>

namespace assist::visual {

class GroupNodeGui : public BaseNodeGui, public ExpandableNodeGui {
    friend class GroupMultiplexorCreator;
public:

    typedef std::shared_ptr<GroupNodeGui> SPtr;
    typedef std::weak_ptr<GroupNodeGui> WPtr;

    GroupNodeGui(core::GroupNode * node)
    : m_ID(this)
    , m_group(node)
    {}

    // virtual ~GroupNodeGui();

    void draw(NodeView * fw) override;

    Vec4f getColor(NodeView * fw);

    float drawHeader(float size) override;

    void resizeAction(NodeView * /*fw*/) override {}

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void show_nodes(NodeView * fw);

    void drawTreeMenu(NodeView * fw) override;

    const char * getName() const override { return m_group->getName(); }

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

    void fit_size_to_childs(NodeView *fw);

    void renderWidget(int /*tabs_y*/, NodeView * /*fw*/) override;

    Iterable<BaseSocket> input_sockets() override;

    Iterable<BaseSocket> output_sockets() override;

    void get_links(std::vector<LinkGui*> & ) override;

    const std::type_info & getOwnerType() override { return typeid(*this); }

    core::GroupNode * getGroup() { return m_group; }

    virtual void group(BaseNodeGui *) {}

    virtual void ungroup() {}

    void notify_external_connection(BaseSocket * internal, BaseSocket * external) {
        if (internal->type() == INPUT) {
            // auto exp = m_group->export_input(internal->getConnectable());
            // auto gui = Node
        } else {
            // auto exp = m_group->export_output(internal->getConnectable());
            // auto pin= Node
        }
    }

private:
    ed::NodeId m_ID;
    core::GroupNode * m_group;

    void draw_external_pins(NodeView * );
    void drawExportedFakeNodes(NodeView* fw);

    std::unordered_set<BaseSocket*> m_mux_selected_sockets;
    std::string m_mux_creation_name;
    const std::type_info * m_mux_selected_type;
    const std::type_info * m_mux_menu_type;

};

}

