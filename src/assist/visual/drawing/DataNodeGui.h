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

    class ResizeArea : public NodeActionGui {
    public:
        ResizeArea(BaseNodeGui * node)
        : m_node(node) {}

        void dragAction(const std::string & cid,NodeView * fw) override { m_node->dragAction(cid,fw); }

        void resizeAction(const std::string & cid,NodeView * fw) override { m_node->resizeAction(cid,fw); }

//        void selectAction(NodeView * fw) override { m_node->selectAction(fw); }

        BaseNodeGui * m_node;
    };

    DataNodeGui(core::BaseDataNode::SPtr node)
    : m_data(node)
    , m_data_type(node->getTypeInfo())
    , m_resize(this) {}

    virtual ~DataNodeGui() { }

    void draw(const std::string & cid,NodeView * fw) override;

    void drawHeader(NodeView * fw) override;

    void drawPins(NodeView * fw) override;

    WidgetData::SPtr getWidget();

    void draw_links(const std::string &, NodeView * ) override {}

    void getLinks(std::vector<LinkGui*> & ) override {}

    core::BaseNode::WPtr getNode() override { return m_data; }

    core::BaseDataNode::WPtr getDataNode() { return m_data; }

    void draw_resize(const std::string & cid, NodeView * fw);

    void dragAction(const std::string & cid,NodeView * fw) override;

    void resizeAction(const std::string & cid,NodeView * /*fw*/) override {
        ImGuiIO& io = ImGui::GetIO();

        auto it=m_params.find(cid);
        if (it == m_params.cend()) return;
        ContextParam & params = it->second;

        Vec2d & pos = params.position;
        Vec2d & size = params.size;
        ImVec2 mouse_pos = ed::ScreenToCanvas(ImGui::GetMousePos());

        if (m_click_time!=io.MouseClickedTime[0]) {
            ImVec2 mouse_click_pos = ed::ScreenToCanvas(io.MouseClickedPos[0]);
            const int CLICK_THRESHOLD = 5;

            ed::NodeId resize_id(&m_resize);
            ImVec2 nodePos = ed::GetNodePosition(resize_id);
            ImVec2 nodeSize = ed::GetNodeSize(resize_id);
//            ImVec2 nodePos = ed::GetNodePosition(m_ID);
//            ImVec2 nodeSize = ed::GetNodeSize(m_ID);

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

//        Vec2d getPosition(const std::string & cid) const { return m_node->getPosition(cid); }

//        Vec2d getSize(const std::string & cid) const { return m_node->getSize(cid); }

//        void setPosition(const std::string & cid,double x,double y) override { m_node->setPosition(cid,x,y); }

//    void selectAction(NodeView * /*fw*/) override {}

//        ResizeArea * getResize() { return this; }

//        std::string getInternalDataName() { return std::string(); }

    Vec4f getColor(NodeView *fw) override;

//    void resizeAction(NodeView * /*fw*/) override {}

    core::BaseConnectable::WPtr getBaseConnectable(bool ) override {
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

    std::string getInternalDataName() { return std::string("DataNodeGui"); }

//    ResizeArea * getResize() override { return &m_resize; }

    void renderWidget(const std::string & cid, int tabs_y,NodeView * fw) override;

private:
    core::BaseDataNode::WPtr m_data;
    const std::type_info &  m_data_type;
    ImVec2 m_minimum_size;
    double m_click_time;
    bool m_resizing[4];
    ResizeArea m_resize;

};

}

