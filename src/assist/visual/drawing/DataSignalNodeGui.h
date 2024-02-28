#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/PinGui.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/node-editor.h>

namespace assist::visual {

class NodeView;

class DataSignalNodeGui : public BaseNodeGui, public Connectable {
public:

    typedef std::shared_ptr<DataSignalNodeGui> SPtr;

    DataSignalNodeGui(core::BaseDataSignalNode::SPtr node)
    : m_data(node)
    , m_data_type(node->getTypeInfo())
    , m_resize(this) {}

    virtual ~DataSignalNodeGui() { }

    void drawHeader(NodeView * fw) override;

    void drawPins(NodeView * fw) override;

    WidgetData::SPtr getWidget() override;

    void draw_links(const std::string &, NodeView * ) override;

    void getLinks(std::vector<LinkGui*> & ) override;

    core::BaseNode::WPtr getNode() override { return m_data; }

//    core::BaseDataNode::WPtr getDataNode() { return m_data; }

    void dragAction(const std::string & cid,NodeView * /*fw*/) override {
        auto pos = ed::GetNodePosition(getId());
        setPosition(cid,pos.x,pos.y);
    }

    ImColor getColor(NodeView *fw) override;

//    void resizeAction(NodeView * /*fw*/) override {}

//    void selectAction(NodeView * /*fw*/) override {}

    core::BaseConnectable::WPtr getBaseConnectable() override {
        return m_data;
    }

    const std::type_info & getTypeInfo() const override {
        return m_data_type;
    }

    //data cannot handle connections
//    bool canHandleConnection() override { return false; }

    bool canConnect(bool type, Connectable * c) override {
        if (!type) return false;

        auto owner = m_data.lock();
        if(!owner) return false;
        return owner->canConnect(c->getTypeInfo());
    }

    void connect(bool type, Connectable * c) override {
        if (!type) return;

        auto owner = m_data.lock();
        if(!owner) return ;

        auto d = c->getBaseConnectable().lock();
        if (d) owner->connect(d.get());
    }

    void disconnect(bool type, Connectable * c) override {
        if (!type) return;

        auto owner = m_data.lock();
        if(!owner) return ;

        auto d = c->getBaseConnectable().lock();
        if (d) owner->disconnect(d.get());
        else owner->disconnect(NULL);
    }

//    const std::type_info & getTypeInfo() const {
//        if (!m_data.lock()) return typeid(NULL);
//        return m_data.lock()->getTypeInfo();
//    }

    std::string getInternalDataName() { return std::string("DataSignalNodeGui"); }

    ResizeArea * getResize() override { return &m_resize; }

private:
    core::BaseDataSignalNode::WPtr m_data;
    const std::type_info &  m_data_type;
    ResizeArea m_resize;
    std::map<core::BaseConnectable*,std::shared_ptr<LinkGui> > m_internal_link;

};

}

