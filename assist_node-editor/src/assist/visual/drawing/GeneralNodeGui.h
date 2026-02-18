#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/ResizeAreaGui.h>
#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

// Tiny class allowing to open and close node
// class ExpandableNodeGui : public virtual core::ParamsContainer {
// public:
//     Params<bool> is_expanded;

//     ExpandableNodeGui() 
//         : is_expanded(_init(false,"expanded",""))
//     {}

//     bool isExpanded() const { return is_expanded.getValue(); }
// };


class GeneralNodeGui : public BaseNodeGui {
public:

    typedef std::shared_ptr<GeneralNodeGui> SPtr;
    typedef std::weak_ptr<GeneralNodeGui> WPtr;

    GeneralNodeGui(core::BaseNode* node)
    : m_resize(this)
    , m_node(node) {}

    virtual core::BaseNode * getNode() { return m_node; };

    float drawHeader(float size) override;

    void drawPins(NodeView * fw);

    void draw(NodeView * fw) override;

    void get_links(std::vector<LinkGui*> & links) override;

    void dragAction(NodeView * /*fw*/) override;

    void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void drawTreeMenu(NodeView * fw) override;

    const char * getName() override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * fw) override;

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode * > & /*parentMap*/) override {}

    void draw_resize(NodeView * fw);

    void renderWidget(int , NodeView * ) override;

    void gather_sockets(std::vector<BaseSocket*> & /*sockets*/) const override {}

    const std::type_info & getOwnerType() override { return getNode()->getTypeInfo(); }

private:
    ResizeAreaGui m_resize;

protected:
    core::BaseNode* m_node;

    void showNodeInsights(core::BaseNode * task);

    virtual Vec4f getColor(NodeView * fw);
};

}

