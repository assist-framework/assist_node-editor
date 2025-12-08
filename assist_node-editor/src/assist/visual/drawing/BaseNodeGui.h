#pragma once


#include <assist/core/model/Base.h>
#include <assist/core/type/Vec.h>
#include <assist/visual/node-editor.h>
#include <assist/core/model/Base.h>
#include <assist/visual/widget/WidgetData.h>
#include <assist/core/Context.h>

namespace assist::visual {

#define VALID_ALPHA 255
#define INVALID_ALPHA 150
#define HOVER_TIME 0

class NodeView;
class LinkGui;
class NodePinGui;
class BaseSocket;

class NodeActionGui {
public:

    typedef std::shared_ptr<NodeActionGui> SPtr;

    virtual void dragAction(NodeView * /*fw*/) = 0;

    virtual void resizeAction(NodeView * /*fw*/) = 0;

    virtual void menuAction(NodeView * /*fw*/) = 0;

    virtual void doubleClickAction(NodeView * /*fw*/) = 0;

    virtual void showInsight(std::chrono::system_clock::time_point &beginHooverTime, void *&hoover) = 0;

    virtual void drawTreeMenu(NodeView * fw) = 0;

    virtual ed::NodeId getId() const = 0;

};

struct ContextParam {
    Vec2d position;
    Vec2d size;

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

    virtual float drawHeader(float size) = 0;

    virtual void draw(NodeView * fw) = 0;

    virtual void get_links(std::vector<LinkGui*> & links) = 0;

    virtual const char * getName() = 0;

    virtual void deleteNode() = 0;

    virtual core::BaseNode::SPtr duplicate(NodeView * fw) = 0;

    virtual void connect_duplicate(std::map<BaseNodeGui*,core::BaseNode *>  & parentMap) = 0;

    ed::NodeId getId() const override { return m_ID; }

    void resize(const std::string & cid,double w,double h) {
        if (w<m_header_size[0]) w = m_header_size[0];
        if (h<m_header_size[1]) h = m_header_size[1];

        m_params[cid].size = Vec2d(w,h);
    }

    void resize(const std::string & cid,ImVec2 size) {
        resize(cid,size.x,size.y);
    }

    inline double width(const std::string & cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return m_header_size[0];

        return it->second.size[0];
    }

    inline double height(const std::string & cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return m_header_size[1];

        return it->second.size[1];
    }

    inline Vec2d getSize(const std::string & cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return m_header_size;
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

    inline double size_padding_x() {
        return  ed::GetStyle().NodePadding.x + ed::GetStyle().NodePadding.y;
    }

    inline double size_padding_y() {
        return  ed::GetStyle().NodePadding.y + ed::GetStyle().NodePadding.w;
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

    std::map<std::string,ContextParam> & getContextParams() { return m_params; }

    size_t getGroup() { return p_group.getValue() ; }

    void setGroup(size_t g) { p_group.setValue(g); }

    void clearGroup() { p_group.setValue(0); }

    virtual void fillGrouped(size_t g, std::set<BaseNodeGui *> & res) {
        if (getGroup() == g)
            res.insert(this);
    }

    virtual void gather_sockets(std::vector<BaseSocket*> &sockets) const = 0;

    void reset_visibility();

protected:
    Params<size_t> p_group;

    ed::NodeId m_ID;
    std::map<std::string,ContextParam> m_params;

    Vec2d m_header_size;

    BaseNodeGui()
    : p_tag(initParams(&p_tag,"tag",""))
    , p_group(initParams(&p_group,(size_t)0,"group",""))
    , m_ID(this) {}
};

}

