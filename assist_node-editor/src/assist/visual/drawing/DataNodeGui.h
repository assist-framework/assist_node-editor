#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/links/DataLinks.h>

#include <assist/visual/drawing/GeneralNodeGui.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/ResizeAreaGui.h>
#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

class NodeView;

class DataNodeGui : public GeneralNodeGui {
public:

    typedef std::shared_ptr<DataNodeGui> SPtr;

    DataNodeGui(core::BaseDataNode * node)
    : GeneralNodeGui(node)
    , m_data(node)
    , m_resize(this)
    , m_show_widget(true)
    {}

    virtual ~DataNodeGui() { }

    void get_links(std::vector<LinkGui*> & links) override;

    void dragAction(NodeView * fw) override;

    // void resizeAction(NodeView * fw) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    core::BaseNode * getNode() override { return m_data; }

    float drawHeader(float size) override;

    void drawTreeMenu(NodeView * fw) override;

    const char * getName() override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * fw) override;

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode*> & /*parentMap*/) override {}

    const std::type_info & getTypeInfo() const override {
        return m_data->getTypeInfo();
    }

    core::BaseDataNode * getDataNode() { return m_data; }

    void renderWidget(int tabs_y,NodeView * fw) override;

    core::BaseDataNode * getData() { return m_data; }

    bool isLocalValid() {
        auto n = m_data;
        if (n == NULL) return false;

        return n->isLocalValid();
    }

    void gather_sockets(std::vector<BaseSocket*> & sockets) const override {
        auto pin = NodeEditor::toPinGui<DataNodePin>(m_data);
        if(!pin) return; // should never occur
        
        sockets.push_back(pin->getInSocket());
        sockets.push_back(pin->getOutSocket());
    }

    const std::type_info & getOwnerType() override { return m_data->getTypeInfo(); }

private:
    core::BaseDataNode * m_data;
    ResizeAreaGui m_resize;
    bool m_show_widget;

    void showDataNodeInsights(core::BaseNode * node);

    Vec4f getColor(NodeView * fw) override;
};

}

