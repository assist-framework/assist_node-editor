#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>

#include <assist/core/visual/drawing/BaseNodeGui.h>
#include <assist/core/visual/drawing/PinGui.h>
#include <assist/core/visual/widget/WidgetFactory.h>
#include <assist/core/visual/node-editor.h>

namespace assist::visual {

class NodeView;

class DataNodeGui : public BaseNodeGui, public Connectable {
public:

    class ResizeArea : public BaseNodeGui {
    public:

        ResizeArea(DataNodeGui * node)
        : m_node(node)
		{}

        virtual core::BaseNode::WPtr getNode() { return m_node->m_data; }

        void draw(NodeView * fw) override ;

        void setMinimumSize(const ImVec2 & s) {
            m_minimum_size = s;
        }

        void draw_links(NodeView * ) {}

        void resize(Vec2d size) {
            m_size = size;
        }

//		double width() { return m_size[0]; }

//		double height() { return m_size[1]; }


        void resizeAction(NodeView * /*fw*/) override {
            ImGuiIO& io = ImGui::GetIO();
            Vec2d pos = m_node->getPosition();
            Vec2d size = m_node->getSize();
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
                m_node->setPosition(mouse_pos[0],pos[1]);
                size[0] = pos[0] - mouse_pos[0]  + size[0];

            }

            if (m_resizing[1]) {
                m_node->setPosition(pos[0],mouse_pos[1]);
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
            m_node->resize(size[0], size[1]);
        }

        void selectAction(NodeView * /*fw*/) override {

        }

        DataNodeGui * m_node;
        ImVec2 m_minimum_size;
        Vec2d m_size;
        double m_click_time;
        bool m_resizing[4];
    };

    core::Params<Vec2d> d_size;

    DataNodeGui(core::BaseDataNode::SPtr node)
    : d_size(initParams(&d_size,Vec2d(0,0),"size","Position of the gui node"))
    , m_data(node)
    , m_data_type(node->getTypeInfo())
    , m_resize(this) {
        d_size.addCallback([=]() { m_resize.resize(d_size.getValue()); });
    }

	virtual ~DataNodeGui() { }

    void draw(NodeView * fw) override;

    void draw_links(NodeView * ) {}

    core::BaseNode::WPtr getNode() override { return m_data; }

    core::BaseDataNode::WPtr getDataNode() { return m_data; }

    void dragAction(NodeView * /*fw*/) override {
        auto pos = ed::GetNodePosition(getId());
        setPosition(pos.x,pos.y);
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

	void resize(double w,double h) {
        d_size.setValue(Vec2d(w,h));
	}

	void resize(ImVec2 size) {
		d_size.setValue(Vec2d(size.x,size.y));
	}

	double width() { return d_size.getValue()[0]; }

	double height() { return d_size.getValue()[1]; }

	const Vec2d & getSize() {
		return d_size.getValue();
	}

    void renderWidget();

private:
    core::BaseDataNode::WPtr m_data;
    const std::type_info &  m_data_type;
    ResizeArea m_resize;

    bool m_need_draw;
    double m_widget_pos_x,m_widget_pos_y;
    double m_widget_width,m_widget_height;

};

}

