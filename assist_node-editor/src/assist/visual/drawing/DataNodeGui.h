#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/links/DataLinks.h>

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/PinGui.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/ResizeAreaGui.h>

namespace assist::visual {

class NodeView;

class DataNodeGui : public BaseNodeGui, public ConnectablePin {
    friend class NodeGuiFactory;

public:

    class DataNodePin : public NodePinGui {
    public:

        DataNodePin(DataNodeGui * node)
        : m_node(node)
        , m_pin_in(node)
        , m_pin_out(node) {}

        const char * getName() override { return m_node->getName(); }

        float draw(NodeView * /*fw*/,unsigned /*size*/) override { return 0.0; }

        void draw_in(NodeView * fw, bool callBack = true, int alpha = 255) {
            m_pin_in.draw(fw,callBack,alpha);
        }

        void draw_out(NodeView * fw, bool callBack = true, int alpha = 255) {
            m_pin_out.draw(fw,callBack,alpha);
        }

        core::BaseConnectable::WPtr getBaseConnectable(PinType ) override { return m_node->m_data; }

        const std::type_info& getTypeInfo() const override { return m_node->getTypeInfo(); }

        GuiPinData * getPinDataIn() override { return &m_pin_in; }

        GuiPinData * getPinDataOut() override { return &m_pin_out; }

    private:
        DataNodeGui * m_node;
        PinIn m_pin_in;
        PinDataOut m_pin_out;
    };

    typedef std::shared_ptr<DataNodeGui> SPtr;

    virtual ~DataNodeGui() { }

    void draw(NodeView * fw) override;

    float drawHeader(float size) override;

    void drawPins(NodeView * fw, float size);

    void update_links() override;

    void draw_links(NodeView * fw) override;

    void dragAction(NodeView * fw) override;

    void resizeAction(NodeView * fw) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    core::BaseNode::WPtr getNode() { return m_data; }

    void drawTreeMenu(NodeView * fw) override;

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override;

    const char * getName() override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * fw) override;

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode::SPtr> & parentMap) override {}

    core::BaseConnectable::WPtr getBaseConnectable(PinType ) override { return m_data; }

    const std::type_info & getTypeInfo() const override {
        return m_data.lock()->getTypeInfo();
    }

    BaseWidget::SPtr getWidget();

    core::BaseDataNode::WPtr getDataNode() { return m_data; }


    float drawGroupedPins(NodeView * fw, double sz_x) override {
        auto connectable = m_data.lock();
        if (!connectable) return  0.0;

        auto data_link = connectable->internalData().get<NodePinGui>();
        if (! data_link) return 0.0;

        m_external_pins.clear_pins();

        if (data_link->getInputLinks().size()) m_external_pins.addPinInput(data_link.get());
        if (data_link->getOutputLinks().size()) m_external_pins.addPinOut(data_link.get());

        return m_external_pins.draw(fw,connectable->getName(),sz_x);
    }


//    void draw_resize(NodeView * fw);


//    bool canConnect(bool /*type*/, Connectable * /*c*/) override {
////        if (c->canHandleConnection())
////            return c->canConnect(!type, this);

//        return false;
//    }

//    void connect(bool /*type*/, Connectable * /*c*/) override {
////        if (c->canHandleConnection())
////            c->connect(!type, this);
//    }

//    void disconnect(bool /*type*/, Connectable * /*c*/) override {
////        if (c->canHandleConnection())
////            c->disconnect(!type, c);
//    }

//    const std::type_info & getTypeInfo() const {
//        if (!m_data.lock()) return typeid(NULL);
//        return m_data.lock()->getTypeInfo();
//    }

    void renderWidget(int tabs_y,NodeView * fw) override;

    core::BaseDataNode::WPtr getData() { return m_data; }

    bool isLocalValid() {
        auto n = m_data.lock();
        if (n == NULL) return false;

        return n->isLocalValid();
    }

private:
    core::BaseDataNode::WPtr m_data;
    ResizeAreaGui<DataNodeGui> m_resize;
    bool m_show_widget;
    GroupNodePinGui m_external_pins;

    DataNodeGui(core::BaseDataNode::SPtr node)
    : m_data(node)
    , m_resize(this)
    , m_show_widget(true)
    {}

    void showDataNodeInsights(core::BaseNode * node);

    Vec4f getColor(NodeView * fw);
};

}

