#pragma once

#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>

namespace assist::visual {

class GroupNodeGui : public NodeActionGui, public core::DataContainer {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<GroupNodeGui> SPtr;
    typedef std::weak_ptr<GroupNodeGui> WPtr;

    Data<bool> p_expanded;

    GroupNodeGui()
    : p_expanded(initData(&p_expanded,false,"expanded",""))
    , m_ID(this)
    {}

    virtual ~GroupNodeGui() { }

    void draw(NodeView * fw);

    void drawHeader(NodeView * fw);

    void drawPins(NodeView * fw);

    void update_links();

    void getLinks(std::vector<LinkGui*> & );

    void dragAction(NodeView * /*fw*/) override;

    void resizeAction(NodeView * /*fw*/) override;

    void menuAction(NodeView * fw) override;

    void doubleClickAction(NodeView * /*fw*/) override;

    void show_nodes(NodeView * fw);

    bool isExpanded() const { return p_expanded.getValue(); }

    void group() { p_expanded.setValue(false); }

    void expand() { p_expanded.setValue(true); }

    inline ed::NodeId getId() const { return m_ID; }

    inline void setPositionX(const std::string & cid,double x) {
        // m_params[cid].position[0] = x;
    }

    inline void setPositionY(const std::string & cid,double y) {
        // m_params[cid].position[1] = y;
    }

    virtual void setPosition(const std::string & cid,double x,double y) {
        // m_params[cid].position = Vec2d(x,y);
    }

//    virtual Vec2d getSize(const std::string & cid) const {
//        if (isExpanded()) return BaseNodeGui::getSize(cid);
//        auto it = m_params.find(cid);
//        if(it==m_params.cend()) return Vec2d();
//        return it->second.header_size;
//    }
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
#ifdef DISABLE_NOGROUP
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
#endif
    }

    void translate(const std::string & cid,const Vec2d & t);

    void draw_resize(NodeView * fw);

    ed::NodeId can_group(const std::string & cid, ed::NodeId id, NodeView * fw);

//    void group(const std::string & cid, ed::NodeId id, NodeView * fw);

    size_t getGroupId() {
        return m_ID.Get();
    }

    void fit_size_to_childs(NodeView *fw);

    const std::set<BaseNodeGui::SPtr> & getGroupedNodes() {
        return m_childs;
    }

private:
    ed::NodeId m_ID;
    std::set<BaseNodeGui::SPtr> m_childs;

protected:

    //Pin IN
    void find_pins(NodeView * fw, std::set<GuiPinData*> & rendered_pins,const std::set<core::BaseNode::SPtr> & in);

    void get_internal_nodes(size_t  nodeid, std::set<core::BaseNode::SPtr> & nodes);



};

}

