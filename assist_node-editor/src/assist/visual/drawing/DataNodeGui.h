#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/PinGui.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/NodeGuiFactory.h>

namespace assist::visual {

class NodeView;

class DataNodeGui : public BaseNodeGui, public Connectable {
    friend class NodeGuiFactory;

public:

    class DataNodePin : public NodePinGui {
    public:

        DataNodePin(DataNodeGui * node)
        : m_node(node)
        , m_pin_in(node)
        , m_pin_out(node) {}

        float draw(NodeView * /*fw*/,unsigned /*size*/) override { return 0.0; }

        void draw_in(NodeView * fw, bool callBack = true, int alpha = 255) { m_pin_in.draw(fw,callBack,alpha); }

        void draw_out(NodeView * fw, bool callBack = true, int alpha = 255) { m_pin_out.draw(fw,callBack,alpha);  }

        ed::PinId getInPinId() override { return m_pin_in.getId(); }

        ed::PinId getOutPinId() override { return m_pin_out.getId(); }

        core::BaseConnectable::WPtr getBaseConnectable(PinType ) { return m_node->m_node_wptr; }

        const std::type_info& getTypeInfo() const { return m_node->getTypeInfo(); }

    private:
        DataNodeGui * m_node;
        PinIn m_pin_in;
        PinDataOut m_pin_out;
    };

    typedef std::shared_ptr<DataNodeGui> SPtr;

    virtual ~DataNodeGui() { }

    void draw(NodeView * fw) override;

    void drawHeader(NodeView * fw);

    void drawPins(NodeView * fw);

    void update_links() override;

    void getLinks(std::vector<LinkGui*> & ) override;

    void dragAction(NodeView * fw) override;

    void resizeAction(NodeView * fw) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    core::BaseNode::WPtr getNode() { return m_data; }

    void drawTreeMenu(NodeView * fw) override;

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override;

    const std::string & getName() override;

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * fw) override;

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode::SPtr> & parentMap) override {}

    core::BaseConnectable::WPtr getBaseConnectable(PinType ) override { return m_data; }

    const std::type_info & getTypeInfo() const override {
        return m_data.lock()->getTypeInfo();
    }

    BaseWidget::SPtr getWidget();

    core::BaseDataNode::WPtr getDataNode() { return m_data; }

    void draw_resize(NodeView * fw);

    void save_pin_export(core::helper::TreeElement::SPtr e) {
//        auto node = getData().lock();
//        if (! node) return;

//        for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
//            if ((*it)->internalData().has<ParamExportIn>()) {
//                auto child = core::helper::TreeElement::create("ParamExportIn");
//                child->setAttribute("name",(*it)->getName());
//                e->insertEndChild(child);
//            }

//            if ((*it)->internalData().has<ParamExportOut>()) {
//                auto child = core::helper::TreeElement::create("ParamExportOut");
//                child->setAttribute("name",(*it)->getName());
//                e->insertEndChild(child);
//            }

//            if ((*it)->internalData().has<LinkHideIn>()) {
//                auto child = core::helper::TreeElement::create("LinkHideIn");
//                child->setAttribute("name",(*it)->getName());
//                e->insertEndChild(child);
//            }

//            if ((*it)->internalData().has<LinkHideOut>()) {
//                auto child = core::helper::TreeElement::create("LinkHideOut");
//                child->setAttribute("name",(*it)->getName());
//                e->insertEndChild(child);
//            }
//        }
    }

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

private:
    core::BaseDataNode::WPtr m_data;
    core::BaseConnectable::WPtr m_node_wptr;
    double m_click_time;
    bool m_resizing[4];
    ResizeAreaGui<DataNodeGui> m_resize;
    bool m_show_widget;

    DataNodeGui(core::BaseDataNode::SPtr node)
    : m_data(node)
    , m_node_wptr(node)
    , m_resize(this)
    , m_show_widget(true)
    {}

    void showDataNodeInsights(core::BaseNode * node);

    Vec4f getColor(NodeView * fw);
};

}

