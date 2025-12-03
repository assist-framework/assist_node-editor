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
public:

    typedef std::shared_ptr<DataNodeGui> SPtr;

    DataNodeGui(core::BaseDataNode * node)
    : m_data(node)
    , m_resize(this)
    , m_show_widget(true)
    {}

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

    void renderWidget(int tabs_y,NodeView * fw) override;

    core::BaseDataNode * getData() { return m_data; }

    bool isLocalValid() {
        auto n = m_data;
        if (n == NULL) return false;

        return n->isLocalValid();
    }

    void gather_sockets(std::vector<BaseSocket*> & sockets) const override {
        NodePinGui::SPtr pin = NodeEditor::toGui((core::InternalDataOwner*)m_data);
        auto * data_pin = dynamic_cast<DataNodePin*>(pin.get());
        if(!data_pin) return; // should never occur
        
        sockets.push_back(data_pin->getInSocket());
        sockets.push_back(data_pin->getOutSocket());
    }

private:
    core::BaseDataNode * m_data;
    ResizeAreaGui<DataNodeGui> m_resize;
    bool m_show_widget;

    void showDataNodeInsights(core::BaseNode * node);

    Vec4f getColor(NodeView * fw);
};

}

