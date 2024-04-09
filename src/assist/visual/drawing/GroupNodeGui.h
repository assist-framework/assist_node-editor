#pragma once

#include <assist/core/model/GroupNode.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/node-editor.h>

namespace assist::visual {

class GroupNodeGui : public NodeActionGui, public core::InternalDataContainer::InternalDataWithParams {
public:

    class ResizeArea : public NodeActionGui {
    public:
        ResizeArea(GroupNodeGui * node)
        : m_node(node) {}

        void dragAction(const std::string & cid,NodeView * fw) override { m_node->dragAction(cid,fw); }

        void resizeAction(const std::string & cid,NodeView * fw) override { m_node->resizeAction(cid,fw); }

        GroupNodeGui * m_node;
    };


    typedef std::shared_ptr<GroupNodeGui> SPtr;
    typedef std::weak_ptr<GroupNodeGui> WPtr;

    GroupNodeGui(core::GroupNode::WPtr node)
    : m_node(node)
    , m_expanded(false)
    , m_ID(this)
    , m_resize(this) {}

    virtual ~GroupNodeGui() { }

    void draw(const std::string & cid,NodeView * fw) ;

    void drawHeader(NodeView * fw) ;

    void drawPins(NodeView * fw) ;

    void draw_links(const std::string & cid,NodeView * fw) ;

    void dragAction(const std::string & cid,NodeView * /*fw*/) override;

    void resizeAction(const std::string & /*cid*/,NodeView * /*fw*/) override;

//    void selectAction(NodeView * /*fw*/) override {
//        std::cout << "SELECT GROUP" << std::endl;
//    }

    std::string getInternalDataName() { return std::string("GroupNodeGui"); }

    void show_nodes(NodeView * fw, std::set<core::BaseNode::SPtr> & model_grouped_nodes);

//    void groupNodes(NodeView *fw, size_t nodeid, std::set<core::BaseNode::SPtr> &model_grouped_nodes) ;

    bool isExpanded() { return m_expanded; }

    void group() { m_expanded = true; }

    void expand() { m_expanded = false; }

    inline ed::NodeId getId() const { return m_ID; }

    virtual void setPosition(const std::string & cid,double x,double y) {
        m_params[cid].position = Vec2d(x,y);
    }

    void setPosition(const std::string & cid,const Vec2d & size) {
        setPosition(cid,size[0],size[1]);
    }

    inline bool isInContext(const std::string & cid) const {
        if (cid.empty()) return true;

        auto it=m_params.find(cid);
        return it!=m_params.cend();
    }

    void saveToXml(core::helper::TreeElement::SPtr currXmlElem) override {
//        for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
//            auto view_node = core::helper::TreeElement::create(getInternalDataName());
//            view_node->setAttribute("context",it->first);
//            view_node->setAttribute("position",it->second.position);
//            view_node->setAttribute("size",it->second.size);
//            currXmlElem->insertEndChild(view_node);
//        }

        auto baseNodeGui = core::helper::TreeElement::create(getInternalDataName());

        const auto & p = m_params[""];
        baseNodeGui->setAttribute("position",p.position);
        baseNodeGui->setAttribute("size",p.size);

        for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
            if (it->first.empty()) continue;

            auto view_node = core::helper::TreeElement::create("Param");
            view_node->setAttribute("context",it->first);
            view_node->setAttribute("position",it->second.position);
            view_node->setAttribute("size",it->second.size);
            baseNodeGui->insertEndChild(view_node);
        }

        currXmlElem->insertEndChild(baseNodeGui);
    }

    void loadFromXml(core::helper::TreeElement::SPtr loadedInternalData) override {
        auto & p = m_params[""];
        loadedInternalData->getAttribute("position",p.position);
        loadedInternalData->getAttribute("size",p.size);

        for (unsigned i=0;i<loadedInternalData->childs().size();i++) {
            auto c = loadedInternalData->childs()[i];
            if (c->Value() == "Param") {
                std::string cid("");
                c->getAttribute("context",cid);
                auto & param = m_params[cid];
                c->getAttribute("position",param.position);
                c->getAttribute("size",param.size);
            }
        }

    }


    inline Vec2d getSize(const std::string & cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return Vec2d();
        return it->second.size;
    }

    void draw_resize(const std::string & cid, NodeView * fw);

    bool can_group(const std::string & cid, Vec2d pos,Vec2d size, NodeView * fw);

    inline Vec2d getPosition(const std::string & cid) const {
        auto it=m_params.find(cid);
        if (it==m_params.cend()) return Vec2d();
        return it->second.position;
    }

    size_t getGroupId() {
        auto node = m_node.lock();
        if (!node) return 0;
        return node->getId();
    }

private:
    core::GroupNode::WPtr m_node;
    std::map<std::string,ContextParam> m_params;
    float m_right_column;
    ImVec2 m_minimum_size;
    double m_click_time;
    bool m_resizing[4];
    bool m_expanded;
    ed::NodeId m_ID;

    ResizeArea m_resize;
};

}

