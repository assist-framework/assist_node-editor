#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/links/DataLinks.h>

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/ResizeAreaGui.h>
#include <assist/visual/drawing/NodePinGui.h>

namespace assist::visual {

class NodeView;

class DataNodeGui : public BaseNodeGui {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<DataNodeGui> SPtr;

    virtual ~DataNodeGui() { }

    void draw(NodeView * fw) override;

    float drawHeader(float size) override;

    void drawPins(NodeView * fw, float size);

    void get_links(std::vector<LinkGui*> & links) override;

    void dragAction(NodeView * fw) override;

    void resizeAction(NodeView * fw) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    core::BaseNode * getNode() { return m_data; }

    void drawTreeMenu(NodeView * fw) override;

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override;

    const char * getName() override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * fw) override;

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode*> & /*parentMap*/) override {}

    const std::type_info & getTypeInfo() const override {
        return m_data->getTypeInfo();
    }

    core::BaseDataNode * getDataNode() { return m_data; }

    float drawGroupedPins(NodeView * fw, double sz_x) override {
#ifdef NOINPUT
        auto connectable = m_data;
        if (!connectable) return  0.0;

        auto data_link = connectable->internalData().get<NodePinGui>();
        if (! data_link) return 0.0;

        m_external_pins.clear_pins();

        if (data_link->getInputLinks().size()) m_external_pins.addPinInput(data_link.get());
        if (data_link->getOutputLinks().size()) m_external_pins.addPinOut(data_link.get());

        return m_external_pins.draw(fw,connectable->getName(),sz_x);
#endif
        return 0.0;
    }

    void renderWidget(int tabs_y,NodeView * fw) override;

    core::BaseDataNode * getData() { return m_data; }

    bool isLocalValid() {
        auto n = m_data;
        if (n == NULL) return false;

        return n->isLocalValid();
    }

private:
    core::BaseDataNode * m_data;
    ResizeAreaGui<DataNodeGui> m_resize;
    bool m_show_widget;
    GroupNodePinGui m_external_pins;

    DataNodeGui(core::BaseDataNode * node)
    : m_data(node)
    , m_resize(this)
    , m_show_widget(true)
    , m_external_pins(true)
    {}

    void showDataNodeInsights(core::BaseNode * node);

    Vec4f getColor(NodeView * fw);
};

}

