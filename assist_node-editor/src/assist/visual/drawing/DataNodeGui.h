#pragma once

#include <node-editor.h>

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/links/DataLinks.h>

#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

class NodeView;

class DataNodeGui : public GeneralNodeGui {
public:

    typedef std::shared_ptr<DataNodeGui> SPtr;

    DataNodeGui(core::BaseDataNode * node)
    : GeneralNodeGui(node)
    , m_data(node)
    , m_show_widget(true)
    {}

    virtual ~DataNodeGui() { }

    void get_links(std::unordered_set<LinkGui*> & links) override;

    void menuAction(BaseNodeViewer * fw) override;

    void doubleClickAction(BaseNodeViewer * /*fw*/) override;

    void drawTreeMenu(BaseNodeViewer * fw) override;

    const char * getName() const override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(BaseNodeViewer * fw) override;

    core::BaseDataNode * getDataNode() { return m_data; }

    core::BaseDataNode * getData() { return m_data; }

    bool isLocalValid() {
        auto n = m_data;
        if (n == NULL) return false;

        return n->isLocalValid();
    }

    const std::type_info & getOwnerType() override { return typeid(*m_data); }

    float drawHeader(BaseNodeViewer *fw, float size) override;

private:
    core::BaseDataNode * m_data;
    bool m_show_widget;

    void showDataNodeInsights(core::BaseNode * node);

    Vec4f getColor(BaseNodeViewer * fw) override;
};

}

