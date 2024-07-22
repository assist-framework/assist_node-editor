#pragma once

#include <assist/core/model/GroupNode.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>

namespace assist::visual {

class GroupNodeGui : public BaseNodeGui {
public:

    typedef std::shared_ptr<GroupNodeGui> SPtr;
    typedef std::weak_ptr<GroupNodeGui> WPtr;

    Params<bool> p_expanded;

    GroupNodeGui(core::GroupNode::WPtr node)
    : p_expanded(initParams(&p_expanded,false,"expanded",""))
    , m_node(node)
    , m_ID(this)
//    , m_resize(this)
    {}

    virtual ~GroupNodeGui() { }

    void draw(NodeView * fw) override;

    void drawHeader(NodeView * fw)  override;

    void drawPins(NodeView * fw) override;

    core::BaseNode::WPtr getNode() override { return m_node; }

    void update_links() override;

    void getLinks(std::vector<LinkGui*> & ) override;

    void dragAction(NodeView * /*fw*/) override;

    void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    std::string getInternalDataName() { return std::string("GroupNodeGui"); }

    void show_nodes(NodeView * fw);

    bool isExpanded() const { return p_expanded.getValue(); }

    void group() { p_expanded.setValue(false); }

    void expand() { p_expanded.setValue(true); }

    inline ed::NodeId getId() const { return m_ID; }

    virtual Vec2d getSize(const std::string & cid) const {
        if (isExpanded()) return BaseNodeGui::getSize(cid);
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return Vec2d();
        return it->second.header_size;
    }
//    void saveToXml(core::helper::TreeElement::SPtr currXmlElem) override {
////        for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
////            auto view_node = core::helper::TreeElement::create(getInternalDataName());
////            view_node->setAttribute("context",it->first);
////            view_node->setAttribute("position",it->second.position);
////            view_node->setAttribute("size",it->second.size);
////            currXmlElem->insertEndChild(view_node);
////        }

//        auto baseNodeGui = core::helper::TreeElement::create(getInternalDataName());


//        const auto & p = m_params[""];
//        baseNodeGui->setAttribute("position",p.position);
//        baseNodeGui->setAttribute("size",p.size);

//        for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
//            if (it->first.empty()) continue;

//            auto view_node = core::helper::TreeElement::create("Param");
//            view_node->setAttribute("context",it->first);
//            view_node->setAttribute("position",it->second.position);
//            view_node->setAttribute("size",it->second.size);
//            baseNodeGui->insertEndChild(view_node);
//        }

//        currXmlElem->insertEndChild(baseNodeGui);
//    }

//    void loadFromXml(core::helper::TreeElement::SPtr loadedInternalData) override {
//        auto & p = m_params[""];
//        loadedInternalData->getAttribute("position",p.position);
//        loadedInternalData->getAttribute("size",p.size);

//        for (unsigned i=0;i<loadedInternalData->childs().size();i++) {
//            auto c = loadedInternalData->childs()[i];
//            if (c->Value() == "Param") {
//                std::string cid("");
//                c->getAttribute("context",cid);
//                auto & param = m_params[cid];
//                c->getAttribute("position",param.position);
//                c->getAttribute("size",param.size);
//            }
//        }

//    }

    void save_pin_export(core::helper::TreeElement::SPtr e) {
        auto node = getGroup().lock();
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

    void translate(const std::string & cid,const Vec2d & t) override;

    void draw_resize(NodeView * fw);

    ed::NodeId can_group(const std::string & cid, ed::NodeId id, NodeView * fw);

//    void group(const std::string & cid, ed::NodeId id, NodeView * fw);

    size_t getNodeId() {
        auto node = m_node.lock();
        if (!node) return 0;
        return node->getId();
    }

    size_t getGroupId() {
        auto node = m_node.lock();
        if (!node) return 0;
        return node->getGroupId();
    }

    void renderWidget(int ,NodeView * ) override {}

    void fit_size_to_childs(NodeView *fw);

    core::GroupNode::WPtr getGroup() { return m_node; }

private:
    core::GroupNode::WPtr m_node;
//    float m_right_column;
    ImVec2 m_minimum_size;
//    double m_click_time;
//    bool m_resizing[4];
//    bool m_expanded;
    ed::NodeId m_ID;
//    ResizeAreaGui<GroupNodeGui> m_resize;

protected:

    //Pin IN
    void find_pins(NodeView * fw, std::set<GuiPinData*> & rendered_pins,const std::set<core::BaseNode::SPtr> & in);

    void get_internal_nodes(size_t  nodeid, std::set<core::BaseNode::SPtr> & nodes);

};

}

