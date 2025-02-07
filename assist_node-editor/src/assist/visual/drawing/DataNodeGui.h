#pragma once

#include <assist/core/model/Base.h>
<<<<<<< Updated upstream
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/links/Params.h>
=======
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/links/DataLinks.h>
>>>>>>> Stashed changes
#include <assist/core/model/links/DataLinks.h>

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/PinGui.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/node-editor.h>

namespace assist::visual {

class NodeView;

class DataNodeGui : public BaseNodeGui, public Connectable {
public:

    typedef std::shared_ptr<DataNodeGui> SPtr;

    DataNodeGui(core::BaseDataNode::SPtr node)
    : m_data(node)
    , m_resize(this) {}

    virtual ~DataNodeGui() { }

    void draw(NodeView * fw) override;

    void drawHeader(NodeView * fw) override;

    void drawPins(NodeView * fw) override;

    void update_links() override;

    void getLinks(std::vector<LinkGui*> & ) override;

    void dragAction(NodeView * fw) override;

    void resizeAction(NodeView * fw) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    core::BaseNode::WPtr getNode() override { return m_data; }

    core::BaseConnectable::WPtr getBaseConnectable(bool ) override { return m_data; }

    const std::type_info & getTypeInfo() const override {
        return m_data.lock()->getTypeInfo();
    }

    BaseWidget::SPtr getWidget();

    core::BaseDataNode::WPtr getDataNode() { return m_data; }

    void draw_resize(NodeView * fw);

    void save_pin_export(core::helper::TreeElement::SPtr e) {
        auto node = getData().lock();
        if (! node) return;

        for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
            if ((*it)->internalData().has<ParamExportIn>()) {
                auto child = core::helper::TreeElement::create("ParamExportIn");
                child->setAttribute("name",(*it)->getName());
                e->insertEndChild(child);
            }

            if ((*it)->internalData().has<ParamExportOut>()) {
                auto child = core::helper::TreeElement::create("ParamExportOut");
                child->setAttribute("name",(*it)->getName());
                e->insertEndChild(child);
            }

            if ((*it)->internalData().has<LinkHideIn>()) {
                auto child = core::helper::TreeElement::create("LinkHideIn");
                child->setAttribute("name",(*it)->getName());
                e->insertEndChild(child);
            }

            if ((*it)->internalData().has<LinkHideOut>()) {
                auto child = core::helper::TreeElement::create("LinkHideOut");
                child->setAttribute("name",(*it)->getName());
                e->insertEndChild(child);
            }
        }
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

    std::string getInternalDataName() { return std::string("DataNodeGui"); }

    void renderWidget(int tabs_y,NodeView * fw) override;

    core::BaseDataNode::WPtr getData() { return m_data; }

private:
    core::BaseDataNode::WPtr m_data;
    double m_click_time;
    bool m_resizing[4];
    ResizeAreaGui<DataNodeGui> m_resize;
};

}

