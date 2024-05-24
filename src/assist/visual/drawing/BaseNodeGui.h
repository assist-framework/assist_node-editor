#pragma once


#include <assist/core/model/Base.h>
#include <assist/core/type/Vec.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/node-editor.h>
#include <assist/core/helper/XmlLoader.h>
#include <assist/core/model/Base.h>
#include <assist/visual/widget/WidgetData.h>
#include <assist/core/Context.h>

namespace assist::visual {
#define VALID_ALPHA 255
#define INVALID_ALPHA 150

class NodeView;

class NodeActionGui {
public:
    virtual void dragAction(NodeView * /*fw*/) = 0;

    virtual void resizeAction(NodeView * /*fw*/) = 0;

    virtual void menuAction(NodeView * /*fw*/) = 0;

    virtual void doubleClickAction(NodeView * /*fw*/) = 0;

//    virtual void selectAction(NodeView * /*fw*/) = 0;
};

struct ContextParam {

    ContextParam() : show_widget(true) {}

    Vec2d position;
    Vec2d cursor_position;
    Vec2d size;

    Vec2d header_size;
    Vec2d pin_size;

    bool show_widget;

//        Vec2d widget_pos;
//        Vec2d widget_size;
};

/// Base class to draw a node
///
class BaseNodeGui : public NodeActionGui, public core::InternalDataContainer::InternalDataWithParams {
    friend class ResizeArea;
public:

    typedef std::shared_ptr<BaseNodeGui> SPtr;

    BaseNodeGui()
    : m_ID(this)
    , m_setColor(false)
    , m_grouping(false) {}

    virtual ~BaseNodeGui() {
        ed::DeselectNode(m_ID);
    }

    virtual void draw(NodeView * fw) = 0;

    virtual void draw_links(NodeView * fw) = 0;

    virtual void drawHeader(NodeView * fw) = 0;

    virtual void drawPins(NodeView * fw) = 0;

    virtual core::BaseNode::WPtr getNode() = 0;

    virtual Vec4f getColor(NodeView *fw) = 0;

    inline ed::NodeId getId() const { return m_ID; }

    bool isGrouped(const std::string & cid);

    void resize(const std::string & cid,double w,double h) {
        m_params[cid].size = Vec2d(w,h);
    }

    void resize(const std::string & cid,ImVec2 size) {
        resize(cid,size.x,size.y);
    }

    inline double width(const std::string & cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return 0;

        return it->second.size[0];
    }

    inline double height(const std::string & cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return 0;

        return it->second.size[1];
    }

    inline Vec2d getSize(const std::string & cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return Vec2d();
        return it->second.size;
    }

    inline Vec2d getPosition(const std::string & cid) const {
        auto it=m_params.find(cid);
        if (it==m_params.cend()) return Vec2d();
        return it->second.position;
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

    void setColor(const Vec4f & c) {
        m_setColor = true;
        m_color = c;
    }

    inline bool isSetColor() { return m_setColor; }

    inline const Vec4f & getSetColor() { return m_color; }

    inline void clearColor() { m_setColor = false; }

//    static inline ImRect ImGui_GetItemRect() {
//        return ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
//    }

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
        if (m_setColor) baseNodeGui->setAttribute("color",m_color);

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

    inline void compatibility_loading(core::helper::TreeElement::SPtr loadedInternalData) {
        if (loadedInternalData->Attribute("context") == NULL) {
            std::cerr << "cannot read param without context" << std::endl;
            return;
        }

        std::string cid("");
        Vec2d pos;
        Vec2d size;

        loadedInternalData->getAttribute("context",cid);

        //For compatibility
        if (cid=="0") cid.clear();

        loadedInternalData->getAttribute("position",pos);
        loadedInternalData->getAttribute("size",size);

        m_params[cid].position = pos;
        m_params[cid].size = size;
    }

    void loadFromXml(core::helper::TreeElement::SPtr loadedInternalData) override {        
        if (loadedInternalData->Attribute("context") != NULL) {
            compatibility_loading(loadedInternalData);
            return;
        }

        auto & p = m_params[""];
        loadedInternalData->getAttribute("position",p.position);
        loadedInternalData->getAttribute("size",p.size);
        if (loadedInternalData->Attribute("color")) {
            loadedInternalData->getAttribute("color",m_color);
            m_setColor = true;
        }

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

//    static inline ImRect ImRect_Expanded(const ImRect& rect, float x, float y) {
//        auto result = rect;
//        result.Min.x -= x;
//        result.Min.y -= y;
//        result.Max.x += x;
//        result.Max.y += y;
//        return result;
//    }

    virtual std::string getInternalDataName() = 0;

    virtual void renderWidget(int tabs_y, NodeView * fw) = 0;

    bool getShowWidget(const std::string & cid) {
        return m_params[cid].show_widget;
    }

    void setShowWidget(const std::string & cid,bool b) {
        m_params[cid].show_widget = b;
    }

    static BaseNodeGui::SPtr get_or_create(core::BaseNode::SPtr n);

    void ungroup() {
        auto node = getNode().lock();
        if (!node) return;

        node->clearGroup();
        m_grouping = false;
    }


    void group(size_t groupId) {
        auto node = getNode().lock();
        if (!node) return;

        node->setGroup(groupId);
        m_grouping = false;
    }

protected:
    ed::NodeId m_ID;
    std::map<std::string,ContextParam> m_params;
    Vec4f m_color;
    bool m_setColor;
    bool m_grouping;
};

template<class T>
class ResizeAreaGui : public NodeActionGui {
public:
    ResizeAreaGui(T * node)
    : m_node(node) {}

    void dragAction(NodeView * fw) override { m_node->dragAction(fw); }

    void resizeAction(NodeView * fw) override { m_node->resizeAction(fw); }

    virtual void menuAction(NodeView * fw) override { m_node->menuAction(fw); }

    virtual void doubleClickAction(NodeView * fw) override { m_node->doubleClickAction(fw); }

    T * m_node;
};

}

