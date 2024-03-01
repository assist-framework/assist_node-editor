#pragma once


#include <assist/core/model/Base.h>
#include <assist/core/type/Vec.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/node-editor.h>
#include <assist/core/helper/XmlLoader.h>
#include <assist/core/model/Base.h>
#include <assist/visual/widget/WidgetData.h>

namespace assist::visual {
#define VALID_ALPHA 255
#define INVALID_ALPHA 150

class NodeView;
class ResizeArea;

/// Base class to draw a node
///
class BaseNodeGui : public core::InternalDataContainer::InternalDataWithParams {
    friend class ResizeArea;
public:

    typedef std::shared_ptr<BaseNodeGui> SPtr;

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

    BaseNodeGui()
    : m_ID(this)
    , m_setColor(false) {}

    virtual ~BaseNodeGui() {
        ed::DeselectNode(m_ID);
    }

    virtual void draw(const std::string & cid,NodeView * fw);

    virtual void draw_links(const std::string & cid, NodeView * fw) = 0;

    virtual void drawHeader(NodeView * fw) = 0;

    virtual void drawPins(NodeView * fw) = 0;

    virtual WidgetData::SPtr getWidget() = 0;

    virtual core::BaseNode::WPtr getNode() = 0;

    virtual Vec4f getColor(NodeView *fw) = 0;

    inline ed::NodeId getId() const { return m_ID; }

//    virtual void dragAction(unsigned /*cid*/,NodeView * /*fw*/) {}
    virtual void dragAction(const std::string & cid,NodeView * /*fw*/) {
        auto pos = ed::GetNodePosition(getId());
        setPosition(cid,pos.x,pos.y);
    }

    virtual void resizeAction(const std::string & /*cid*/,NodeView * /*fw*/) {}

    virtual void selectAction(NodeView * /*fw*/) {}

    virtual void validateConnections(NodeView * /*c*/) {}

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

    static inline ImRect ImGui_GetItemRect() {
        return ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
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
        if (m_setColor) baseNodeGui->setAttribute("color",m_color);
        if (! m_help.empty()) baseNodeGui->setAttribute("help",m_help.c_str());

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

        if (loadedInternalData->Attribute("help")) {
            loadedInternalData->getAttribute("help",m_help);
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

    static inline ImRect ImRect_Expanded(const ImRect& rect, float x, float y) {
        auto result = rect;
        result.Min.x -= x;
        result.Min.y -= y;
        result.Max.x += x;
        result.Max.y += y;
        return result;
    }

    virtual std::string getInternalDataName() = 0;

    void renderWidget(const std::string & cid, int tabs_y);

    virtual ResizeArea * getResize() = 0;

    bool getShowWidget(const std::string & cid) {
        return m_params[cid].show_widget;
    }

    void setShowWidget(const std::string & cid,bool b) {
        m_params[cid].show_widget = b;
    }

protected:
    ed::NodeId m_ID;
    std::map<std::string,ContextParam> m_params;
    Vec4f m_color;
    bool m_setColor;
    std::string m_help;
};

class ResizeArea : public BaseNodeGui {
public:

    ResizeArea(BaseNodeGui * node)
    : m_node(node)
    {}

    Vec4f getColor(NodeView * fw) override { return m_node->getColor(fw); }

    core::BaseNode::WPtr getNode() override { return m_node->getNode(); }

    void draw(const std::string & cid,NodeView * fw) override ;

    void drawHeader(NodeView * /*fw*/) override {}

    void drawPins(NodeView * /*fw*/) override {}

    WidgetData::SPtr getWidget() { return NULL; }

    void setMinimumSize(const ImVec2 & s) { m_minimum_size = s; }

    void draw_links(const std::string & ,NodeView * ) override {}

    void resizeAction(const std::string & cid,NodeView * /*fw*/) override {
        ImGuiIO& io = ImGui::GetIO();

        auto it=m_node->m_params.find(cid);
        if (it == m_node->m_params.cend()) return;
        ContextParam & params = it->second;

        Vec2d & pos = params.position;
        Vec2d & size = params.size;
        ImVec2 mouse_pos = ed::ScreenToCanvas(ImGui::GetMousePos());

        if (m_click_time!=io.MouseClickedTime[0]) {
            ImVec2 mouse_click_pos = ed::ScreenToCanvas(io.MouseClickedPos[0]);
            const int CLICK_THRESHOLD = 5;

            ImVec2 nodePos = ed::GetNodePosition(m_ID);
            ImVec2 nodeSize = ed::GetNodeSize(m_ID);

            m_resizing[0] = fabs(mouse_click_pos[0]-nodePos[0])<CLICK_THRESHOLD;
            m_resizing[1] = fabs(mouse_click_pos[1]-nodePos[1])<CLICK_THRESHOLD;
            m_resizing[2] = fabs(mouse_click_pos[0]-(nodePos[0]+nodeSize[0]))<CLICK_THRESHOLD;
            m_resizing[3] = fabs(mouse_click_pos[1]-(nodePos[1]+nodeSize[1]))<CLICK_THRESHOLD;
            m_click_time = io.MouseClickedTime[0];
        }

        if (m_resizing[0]) {
            size[0] = pos[0] - mouse_pos[0]  + size[0];
            pos = Vec2d(mouse_pos[0],pos[1]);
        }

        if (m_resizing[1]) {
            size[1] = pos[1] - mouse_pos[1] + size[1];
            pos = Vec2d(pos[0],mouse_pos[1]);
        }

        if (m_resizing[2]) {
            size[0] = mouse_pos[0] - pos[0];
        }

        if (m_resizing[3]) {
            size[1] = mouse_pos[1] - pos[1];
        }

        if (size[0] < m_minimum_size[0]) size[0] = m_minimum_size[0];
        if (size[1] < m_minimum_size[1]) size[1] = m_minimum_size[1];

//            m_node->resize(cid, size[0], size[1]);
    }

    Vec2d getPosition(const std::string & cid) const { return m_node->getPosition(cid); }

    Vec2d getSize(const std::string & cid) const { return m_node->getSize(cid); }

    void setPosition(const std::string & cid,double x,double y) override { m_node->setPosition(cid,x,y); }

    void selectAction(NodeView * /*fw*/) override {}

    ResizeArea * getResize() { return this; }

    std::string getInternalDataName() { return std::string(); }

    BaseNodeGui * m_node;
    ImVec2 m_minimum_size;
    double m_click_time;
    bool m_resizing[4];
};

}

