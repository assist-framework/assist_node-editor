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

        virtual core::BaseNode * getNode() { return m_node->m_data; }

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
            m_node->resize(ed::GetNodeSize(m_ID));
        }

        void selectAction(NodeView * /*fw*/) override {
        //	if (ed::IsNodeSelected(m_resize.getId()))
        //	{
            ed::SelectNode(m_node->getId(),true);
            ed::DeselectNode(getId());
        }

        DataNodeGui * m_node;
        ImVec2 m_minimum_size;
        Vec2d m_size;
    };

    DataNodeGui(core::BaseDataNode * node)
    : m_data(node)
    , m_resize(this)
	, d_size(initParams(&d_size,Vec2d(0,0),"size","Position of the gui node"))
    {
        m_resize.resize(d_size.getValue());
    }

	virtual ~DataNodeGui() { }

	void draw(NodeView * fw) override;

    void draw_links(NodeView * ) {}

    core::BaseNode * getNode() override { return m_data; }

    core::BaseDataNode * getDataNode() { return m_data; }

    void dragAction(NodeView * /*fw*/) override {
        auto pos = ed::GetNodePosition(getId());
        setPosition(pos.x,pos.y);
    }

//    void resizeAction(NodeView * /*fw*/) override {}

//    void selectAction(NodeView * /*fw*/) override {}

    core::BaseDataContainer* getData() override { return m_data; }

    bool canConnect(Connectable * c) override {
        if (c->getData() != NULL) return false;
        return c->canConnect(this);
    }

    void connect(Connectable * c) override {
        c->connect(this);
    }

    void disconnect(Connectable * ) override {}

    const std::type_info & getTypeInfo() const { return m_data->getTypeInfo(); }

	void resize(double w,double h) {
        std::cout << "resize" << std::endl;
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
    core::BaseDataNode * m_data;
//    PinIn m_input;
//    PinOut m_output;
    ResizeArea m_resize;
	core::Params<Vec2d> d_size;
    bool m_need_draw;
    double m_widget_pos_x,m_widget_pos_y;
    double m_widget_width,m_widget_height;

};

}

