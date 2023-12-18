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

class DataNodeGui : public BaseNodeGui, public Connectable {
public:

    typedef std::shared_ptr<DataNodeGui> SPtr;

    struct ContextParam {
        Vec2d position;
        Vec2d size;

        Vec2d widget_pos;
        Vec2d widget_size;
    };

    class ResizeArea : public BaseNodeGui {
    public:

        ResizeArea(DataNodeGui * node)
        : m_node(node)
		{}

        virtual core::BaseNode::WPtr getNode() { return m_node->m_data; }

        void draw(unsigned cid,NodeView * fw) override ;

        void setMinimumSize(const ImVec2 & s) {
            m_minimum_size = s;
        }

        void draw_links(unsigned ,NodeView * ) {}

        void resizeAction(unsigned cid,NodeView * /*fw*/) override {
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
                pos = Vec2d(mouse_pos[0],pos[1]);
                size[0] = pos[0] - mouse_pos[0]  + size[0];
            }

            if (m_resizing[1]) {
                pos = Vec2d(pos[0],mouse_pos[1]);
                size[1] = pos[1] - mouse_pos[1] + size[1];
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


        Vec2d getPosition(unsigned cid) const { return m_node->getPosition(cid); }

        Vec2d getSize(unsigned cid) const { return m_node->getSize(cid); }

        void setPosition(unsigned cid,double x,double y) override { m_node->setPosition(cid,x,y); }

        void selectAction(NodeView * /*fw*/) override {}

        void addToContext(unsigned ) override {}

        void delToContext(unsigned ) override {}

        DataNodeGui * m_node;
        ImVec2 m_minimum_size;
        double m_click_time;
        bool m_resizing[4];
    };

    DataNodeGui(core::BaseDataNode::SPtr node)
    : m_data(node)
    , m_data_type(node->getTypeInfo())
    , m_resize(this) {
//        d_size.addCallback([=]() { m_resize.resize(d_size.getValue()); });
    }

    void saveToXml(core::helper::TreeElement::SPtr currXmlElem) override {
        for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
            auto view_node = core::helper::TreeElement::create("DataNodeGui");
            view_node->setAttribute("context",it->first);
            view_node->setAttribute("position",it->second.position);
            view_node->setAttribute("size",it->second.size);
            currXmlElem->insertEndChild(view_node);
        }
    }

    void loadFromXml(core::helper::TreeElement::SPtr loadedInternalData) override {
        unsigned cid = 0;
        Vec2d pos;
        Vec2d size;

        loadedInternalData->getAttribute("context",cid);
        loadedInternalData->getAttribute("position",pos);
        loadedInternalData->getAttribute("size",size);

        m_params[cid].position = pos;
        m_params[cid].size = size;
    }

	virtual ~DataNodeGui() { }

    void draw(unsigned cid,NodeView * fw) override;

    void draw_links(unsigned, NodeView * ) override {}

    void getLinks(std::vector<LinkGui*> & ) override {}

    core::BaseNode::WPtr getNode() override { return m_data; }

    core::BaseDataNode::WPtr getDataNode() { return m_data; }

    void dragAction(unsigned cid,NodeView * /*fw*/) override {
        auto pos = ed::GetNodePosition(getId());
        setPosition(cid,pos.x,pos.y);
    }

//    void resizeAction(NodeView * /*fw*/) override {}

//    void selectAction(NodeView * /*fw*/) override {}

    core::BaseDataContainer::WPtr getDataContainer() override {
        return m_data;
    }

    const std::type_info & getTypeInfo() const override {
        return m_data_type;
    }

    //data cannot handle connections
//    bool canHandleConnection() override { return false; }

    bool canConnect(bool /*type*/, Connectable * /*c*/) override {
//        if (c->canHandleConnection())
//            return c->canConnect(!type, this);

        return false;
    }

    void connect(bool /*type*/, Connectable * /*c*/) override {
//        if (c->canHandleConnection())
//            c->connect(!type, this);
    }

    void disconnect(bool /*type*/, Connectable * /*c*/) override {
//        if (c->canHandleConnection())
//            c->disconnect(!type, c);
    }

//    const std::type_info & getTypeInfo() const {
//        if (!m_data.lock()) return typeid(NULL);
//        return m_data.lock()->getTypeInfo();
//    }

    void resize(unsigned cid,double w,double h) {
        m_params[cid].size = Vec2d(w,h);
	}

    void resize(unsigned cid,ImVec2 size) {
        resize(cid,size.x,size.y);
	}

    inline double width(unsigned cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return 0;

        return it->second.size[0];
    }

    inline double height(unsigned cid) const {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return 0;

        return it->second.size[1];
    }

    inline Vec2d getSize(unsigned cid) const override {
        auto it = m_params.find(cid);
        if(it==m_params.cend()) return Vec2d();
        return it->second.size;
	}

    inline Vec2d getPosition(unsigned cid) const override {
        auto it=m_params.find(cid);
        if (it==m_params.cend()) return Vec2d();
        return it->second.position;
    }

    inline void setPosition(unsigned cid,double x,double y) override {
        m_params[cid].position = Vec2d(x,y);
    }

    void setPosition(unsigned cid,const Vec2d & size) {
        setPosition(cid,size[0],size[1]);
    }

    void renderWidget(unsigned cid, int tabs_y);

    inline bool isInContext(unsigned cid) const {
        auto it=m_params.find(cid);
        return it!=m_params.cend();
    }

    inline void addToContext(unsigned cid) {
        if (isInContext(cid)) return;
        m_params[cid] = m_params[0];
    }

    inline void delToContext(unsigned cid) {
        if (cid == 0) return;
        m_params.erase(cid);
    }

    void getActiveContexts(std::set<unsigned> & ctx) {
        for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
            ctx.insert(it->first);
        }
    }



private:
    core::BaseDataNode::WPtr m_data;
    const std::type_info &  m_data_type;
    ResizeArea m_resize;
    std::map<unsigned,ContextParam> m_params;

    bool m_need_draw;

};

}

