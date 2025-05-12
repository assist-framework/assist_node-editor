#pragma once


#include <assist/core/model/Base.h>
#include <assist/core/type/Vec.h>
#include <assist/visual/node-editor.h>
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
    Vec2d size;
    size_t group;
};

/// Base class to draw a node
///
class BaseNodeGui : public NodeActionGui, public core::InternalData {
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

    virtual void renderWidget(int tabs_y, NodeView * fw) = 0;

    inline bool hasParam(const std::string & cid) const {
        auto it=m_params.find(cid);
        return it!=m_params.cend();
    }

    void export_pin(core::BaseConnectable* c) { m_export.erase(c); }

    void hide_pin(core::BaseConnectable* c) { m_export.insert(c); }

    bool is_hidden(core::BaseConnectable* c) { return m_export.find(c) == m_export.cend(); }

    std::map<std::string,ContextParam> & getContextParams() { return m_params; }

    size_t getGroup(const std::string & cid) {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return 0;
        return it->second.group;
    }

    void setGroup(const std::string & cid,size_t g) {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return;

        m_params[cid].group = g;
    }

protected:
    ed::NodeId m_ID;
    std::map<std::string,ContextParam> m_params;
    Vec2d m_minimum_size;
    std::set<core::BaseConnectable*> m_export;

    Vec2d m_cursor_position;
    Vec2d m_header_size;
    Vec2d m_pin_size;
    Vec2d m_widget_size;


    BaseNodeGui()
    : p_tag(initParams(&p_tag,"tag",""))
    , m_ID(this) {}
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

