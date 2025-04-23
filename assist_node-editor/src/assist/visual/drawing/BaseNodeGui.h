#pragma once


#include <assist/core/model/Base.h>
#include <assist/core/type/Vec.h>
#include <assist/visual/node-editor.h>
#include <assist/core/helper/XmlLoader.h>
#include <assist/core/model/Base.h>
#include <assist/visual/widget/WidgetData.h>
#include <assist/core/Context.h>
#include <assist/core/model/internaldata/InternalDataHelp.h>

namespace assist::visual {

#define VALID_ALPHA 255
#define INVALID_ALPHA 150
#define HOVER_TIME 1000

class NodeView;
class LinkGui;

class NodeActionGui {
public:

    typedef std::shared_ptr<NodeActionGui> SPtr;

    virtual void dragAction(NodeView * /*fw*/) = 0;

    virtual void resizeAction(NodeView * /*fw*/) = 0;

    virtual void menuAction(NodeView * /*fw*/) = 0;

    virtual void doubleClickAction(NodeView * /*fw*/) = 0;

//    virtual void selectAction(NodeView * /*fw*/) = 0;

    virtual void drawTreeMenu(NodeView * fw) = 0;

    virtual ed::NodeId getId() const = 0;

};

struct ContextParam {
    Vec2d position;
    Vec2d cursor_position;
    Vec2d size;

    Vec2d header_size;
    Vec2d pin_size;

    Vec2d widget_size;
};

/// Base class to draw a node
///
class BaseNodeGui : public NodeActionGui, public core::InternalDataContainer::InternalData {
    friend class ResizeArea;
public:

    typedef std::shared_ptr<BaseNodeGui> SPtr;
    typedef std::weak_ptr<BaseNodeGui> WPtr;

    Params<std::string> p_tag;

    virtual ~BaseNodeGui() {
        ed::DeleteNode(m_ID);
    }

    virtual void getLinks(std::vector<LinkGui*> & ) = 0;

    virtual void draw(NodeView * fw) = 0;

    virtual void update_links() = 0;

    virtual void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) = 0;
    virtual const std::string &getName() = 0;
    virtual void deleteNode() = 0;
    virtual core::BaseNode::SPtr duplicate(NodeView * fw) = 0;
    virtual void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode::SPtr>  & parentMap) = 0;

    ed::NodeId getId() const override { return m_ID; }

    bool isGrouped(const std::string & cid) {
         auto it=m_params.find(cid);
         if (it!=m_params.cend()) return false;

        if (m_group_ID) return true;
        return false;
    }

    void resize(const std::string & cid,double w,double h) {
        if (w<m_minimum_size[0]) w = m_minimum_size[0];
        if (h<m_minimum_size[1]) h = m_minimum_size[1];

        m_params[cid].size = Vec2d(w,h);
    }

    void resize(const std::string & cid,ImVec2 size) {
        resize(cid,size.x,size.y);
    }

    inline double width(const std::string & cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return m_minimum_size[0];

        return it->second.size[0];
    }

    inline double height(const std::string & cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return m_minimum_size[1];

        return it->second.size[1];
    }

    inline Vec2d getSize(const std::string & cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return m_minimum_size;
        return it->second.size;
    }

    inline Vec2d getPosition(const std::string & cid) const {
        auto it=m_params.find(cid);
        if (it==m_params.cend()) return Vec2d();
        return it->second.position;
    }

    inline void setPositionX(const std::string & cid,double x) {
        m_params[cid].position[0] = x;
    }

    inline void setPositionY(const std::string & cid,double y) {
        m_params[cid].position[1] = y;
    }

    virtual void setPosition(const std::string & cid,double x,double y) {
        m_params[cid].position = Vec2d(x,y);
    }

    virtual void translate(const std::string & cid,const Vec2d & t) {
        m_params[cid].position += t;
    }

    void setPosition(const std::string & cid,const Vec2d & size) {
        setPosition(cid,size[0],size[1]);
    }

    inline bool isInContext(const std::string & cid) const {
        if (cid.empty()) return true;

        auto it=m_params.find(cid);
        return it!=m_params.cend();
    }

    inline void addToContext(const std::string & cid_src,const std::string & cid_dst) {
        if (isInContext(cid_dst)) return;
        m_params[cid_dst] = m_params[cid_src];
    }

    inline void delToContext(const std::string & cid) {
        if (cid.empty()) return; // cannot delete to main context
        m_params.erase(cid);
    }

    inline void moveToContext(const std::string & cid_src,const std::string & cid_dst) {
        m_params[cid_dst] = m_params[cid_src];
        if (cid_src.empty()) return; // cannot delete to main context
        m_params.erase(cid_src);
    }

    void getActiveContexts(std::set<std::string> & ctx) {
        for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
            ctx.insert(it->first);
        }
    }

    void setTag(const std::string & tag) {
        p_tag.setValue(tag);
    }

    void clearTag() {
        p_tag.setValue("");
    }

    const std::string & getTag() {
        return p_tag.getValue();
    }

    void saveToXml(core::helper::TreeElement::SPtr baseNodeGui) override {
//        core::InternalDataContainer::InternalDataWithParams::saveToXml(currXmlElem);

//        auto baseNodeGui = core::helper::TreeElement::create(getInternalDataName());

        for (auto itdp = this->getParams().cbegin(); itdp != this->getParams().cend(); itdp++)
            baseNodeGui->setAttribute((*itdp)->getName(), (*itdp)->getValueString());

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

        save_pin_export(baseNodeGui);

//        auto node = getNode().lock();
//        if (node != NULL) {
//            if (node->internalData().has<HideWidget>()) {
//                baseNodeGui->insertEndChild(core::helper::TreeElement::create("HideWidget"));
//            }
//        }
    }

    virtual void save_pin_export(core::helper::TreeElement::SPtr ) {}

    void loadFromXml(core::helper::TreeElement::SPtr loadedInternalData) override {        
//        core::InternalDataContainer::InternalDataWithParams::loadFromXml(loadedInternalData);

        for (auto it=loadedInternalData->attributes().cbegin(); it!=loadedInternalData->attributes().cend(); it++) {
            this->setAttribute(it->first, it->second);
        }

        auto & p = m_params[""];
        loadedInternalData->getAttribute("position",p.position);
        loadedInternalData->getAttribute("size",p.size);

//        auto node = getNode().lock();
//        if (! node) return;

//        for (unsigned i=0;i<loadedInternalData->childs().size();i++) {
//            auto c = loadedInternalData->childs()[i];
//            if (c->Value() == "Param") {
//                std::string cid("");
//                c->getAttribute("context",cid);
//                auto & param = m_params[cid];
//                c->getAttribute("position",param.position);
//                c->getAttribute("size",param.size);
//            } else if (c->Value() == "ParamExportOut") {
//                std::string name;
//                c->getAttribute("name",name);
//                auto p = node->getConnectable(name,"OUTPUT");
//                if (p) p->internalData().get_or_create<ParamExportOut>();
//            } else if (c->Value() == "ParamExportIn") {
//                std::string name;
//                c->getAttribute("name",name);
//                auto p = node->getConnectable(name,"INPUT");
//                if (p) p->internalData().get_or_create<ParamExportIn>();
//            } else if (c->Value() == "LinkHideIn") {
//                std::string name;
//                c->getAttribute("name",name);
//                auto p = node->getConnectable(name,"INPUT");
//                if (p) p->internalData().get_or_create<LinkHideIn>();
//            } else if (c->Value() == "LinkHideIn") {
//                std::string name;
//                c->getAttribute("name",name);
//                auto p = node->getConnectable(name,"OUTPUT");
//                if (p) p->internalData().get_or_create<LinkHideOut>();
//            } else if (c->Value() == "HideWidget") {
//                node->internalData().get_or_create<HideWidget>();
//            }
//        }

    }

//    static inline ImRect ImRect_Expanded(const ImRect& rect, float x, float y) {
//        auto result = rect;
//        result.Min.x -= x;
//        result.Min.y -= y;
//        result.Max.x += x;
//        result.Max.y += y;
//        return result;
//    }

    virtual void renderWidget(int tabs_y, NodeView * fw) = 0;

    void ungroup() {
        m_group_ID = 0;
    }

    void group(ed::NodeId groupId) {
        m_group_ID = groupId;
    }

    inline bool hasParam(const std::string & cid) const {
        auto it=m_params.find(cid);
        return it!=m_params.cend();
    }

    ed::NodeId getGroupId() { return m_group_ID; }

    void export_pin(core::BaseConnectable* c) { m_export.erase(c); }

    void hide_pin(core::BaseConnectable* c) { m_export.insert(c); }

    bool is_hidden(core::BaseConnectable* c) { return m_export.find(c) == m_export.cend(); }

protected:
    ed::NodeId m_ID;
    ed::NodeId m_group_ID;
    std::map<std::string,ContextParam> m_params;
    Vec2d m_minimum_size;
    std::set<core::BaseConnectable*> m_export;

    BaseNodeGui()
    : p_tag(initParams(&p_tag,"tag",""))
    , m_ID(this)
    , m_group_ID(0) {}
};

template<class T>
class ResizeAreaGui : public NodeActionGui {
public:
    ResizeAreaGui(T * node)
    : m_node(node) {}

    void dragAction(NodeView * fw) override { m_node->dragAction(fw); }

    void resizeAction(NodeView * fw) override { m_node->resizeAction(fw); }

    void menuAction(NodeView * fw) override { m_node->menuAction(fw); }

    void doubleClickAction(NodeView * fw) override { m_node->doubleClickAction(fw); }

    void drawTreeMenu(NodeView * fw)  override { m_node->drawTreeMenu(fw); }

    ed::NodeId getId() const override { return m_node->getId(); }

    T * m_node;
};

}

