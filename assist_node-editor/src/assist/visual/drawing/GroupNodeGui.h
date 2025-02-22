#pragma once

#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>

namespace assist::visual {

class GroupNodeGui : public BaseNodeGui {
    friend class NodeGuiFactory;

public:

    typedef std::shared_ptr<GroupNodeGui> SPtr;
    typedef std::weak_ptr<GroupNodeGui> WPtr;

    Data<std::string> p_name;
    Data<bool> p_expanded;

    GroupNodeGui()
    : p_name(initData(&p_name,std::string("group"),"name",""))
    , p_expanded(initData(&p_expanded,false,"expanded",""))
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

    void drawTreeMenu(NodeView * fw) override;

    void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) override;

    const std::string & getName() override { return p_name.getValue() ; }

    void deleteNode() override;

    core::BaseNode::SPtr duplicate(NodeView * fw) override {}

    void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode::SPtr> & parentMap) override {}

    inline bool isInContext(const std::string & cid) const {
        if (cid.empty()) return true;

        auto it=m_params.find(cid);
        return it!=m_params.cend();
    }

    void group() { p_expanded.setValue(false); }

    void expand() { p_expanded.setValue(true); }

    inline ed::NodeId getId() const { return m_ID; }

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

    void resize(const std::string & cid,double w,double h) {
        if (w<m_minimum_size[0]) w = m_minimum_size[0];
        if (h<m_minimum_size[1]) h = m_minimum_size[1];

        m_params[cid].size = Vec2d(w,h);
    }

    void resize(const std::string & cid,ImVec2 size) {
        resize(cid,size.x,size.y);
    }

    void draw_resize(NodeView * fw);

    ed::NodeId can_group(const std::string & cid, ed::NodeId id, NodeView * fw);

//    void group(const std::string & cid, ed::NodeId id, NodeView * fw);

    size_t getGroupId() {
        return m_ID.Get();
    }

    void fit_size_to_childs(NodeView *fw);

    const std::set<BaseNodeGui::WPtr> & getGroupedNodes() {
        return m_childs;
    }


    inline void renderWidget(int tabs_y, NodeView * fw) {

    }


private:
    ed::NodeId m_ID;
    std::set<BaseNodeGui::WPtr> m_childs;
    Vec2d m_minimum_size;

protected:

    //Pin IN
    void find_pins(NodeView * fw, std::set<GuiPinData*> & rendered_pins,const std::set<core::BaseNode::SPtr> & in);

    void get_internal_nodes(size_t  nodeid, std::set<core::BaseNode::SPtr> & nodes);



};

}

