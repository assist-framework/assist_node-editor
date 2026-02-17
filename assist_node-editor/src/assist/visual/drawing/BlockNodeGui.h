#pragma once

#include <assist/visual/drawing/ResizeAreaGui.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/node-editor.h>
#include <imgui_node_editor.h>
#include <imgui_node_editor_internal.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/BlockPositionFactory.h>

namespace assist::visual {

class BlockNodeGui : public BaseNodeGui {
public:

    typedef std::shared_ptr<BlockNodeGui> SPtr;
    typedef std::weak_ptr<BlockNodeGui> WPtr;

    Params<bool> p_expanded;

    BlockNodeGui(core::BlockNode * node)
    : p_expanded(_init(false,"expanded",""))
    , m_ID(this)
    , m_group_area(this)
    , m_node(node)
    {
        visual::BlockPositionFactory::invoke(m_node);
    }

    virtual ~BlockNodeGui() { }

    void draw(NodeView * fw) override;

    Vec4f getColor(NodeView * fw);

    float drawHeader(float size) override;

    void drawPins(NodeView * fw,float sz);

    void get_links(std::vector<LinkGui*> & links) override;

    void dragAction(NodeView * /*fw*/) override;

    void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void show_nodes(NodeView * fw);

    bool isExpanded() const { return p_expanded.getValue(); }

    void drawTreeMenu(NodeView * fw) override;

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override;

    const char * getName() override { return m_node->getName(); }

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

    BlockNodeGui * can_group(const std::string & cid, ax::NodeEditor::NodeId id,  NodeView * fw);

    void fit_size_to_childs(NodeView *fw);

    inline void renderWidget(int /*tabs_y*/, NodeView * /*fw*/) override {}

    void ungroup(NodeView * fw, BaseNodeGui * gui) {
        gui->clearGroup();
        fit_size_to_childs(fw);
    }

    std::vector<BaseNodeGui *> getChilds();

    void gather_sockets(std::vector<BaseSocket*> & sockets) const override {
        for(core::BlockNode::BlockInput* input : m_node->getInputs()) {
            auto pin = NodeEditor::toPinGui<BlockInputPin>(input);
            if(pin)
                sockets.push_back(pin->getInSocket());
        }

        for(core::BlockNode::BlockOutput* output : m_node->getOutputs()) {
            auto pin = NodeEditor::toPinGui<BlockOutputPin>(output);
            if(pin)
                sockets.push_back(pin->getOutSocket());
        }
    }

    void setPosition(const std::string & cid,double x,double y) override {
        BaseNodeGui::setPosition(cid,x,y);
        auto model_grouped_nodes = getChilds();
        for (auto it = model_grouped_nodes.cbegin();it != model_grouped_nodes.cend();it++) {
            auto p = (*it)->getPosition(cid);
            (*it)->setPosition(cid,p[0] + x,p[1] + y);
        }
    }

    const std::type_info & getOwnerType() { return m_node->getTypeInfo(); }

private:
    ed::NodeId m_ID;
    GoupAreaGui<BlockNodeGui> m_group_area;
    core::BlockNode * m_node;
};

}

