#pragma once

#include <node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/ContextNodeGui.h>

namespace assist::visual {

class GroupNodeGui : public ContextNodeGui {
    friend class GroupMultiplexorCreator;
public:

    typedef std::shared_ptr<GroupNodeGui> SPtr;
    typedef std::weak_ptr<GroupNodeGui> WPtr;

    GroupNodeGui(core::GroupNode * node)
    : ContextNodeGui(node)
    , m_group(node)
    {
        m_mux_creation_name = "multiplex";
    }

    Vec4f getColor(BaseNodeViewer * fw) override;

    void menuAction(BaseNodeViewer * fw) override;

    void drawTreeMenu(BaseNodeViewer * fw) override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(BaseNodeViewer * /*fw*/) override { return NULL; }

private:
    std::string m_mux_creation_name;
    core::GroupNode * m_group;


};

}

