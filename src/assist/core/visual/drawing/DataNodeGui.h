#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>

#include <assist/core/visual/drawing/BaseNodeGui.h>
#include <assist/core/visual/drawing/PinGui.h>
#include <assist/core/visual/widget/WidgetFactory.h>
#include <imgui_node_editor_internal.h>
#include <imgui_node_editor_internal.inl>


namespace assist::visual {

class NodeView;


//
//class CompositePinIn : public CompositePinGui {
//public:
//
//	CompositePinIn(core::BaseDataComposite * l)
//			: CompositePinGui(l) {}
//
//	float draw(NodeView * fw,unsigned size ) override {
//		float calc = ImGui::CalcTextSize(m_owner->getName().c_str()).x;
//
//
//
//
//		SigPinIn * pin_in = m_owner->internalData().get_or_create<SigPinIn>(this);
//
//		pin_in->draw(fw,getOwner()->getLinked().size());
//		ImGui::SameLine(0);
//
//
//		const int s_PinIconSize = 24;
//		float initY = ImGui::GetCursorPosY() ;
//		ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(m_owner->getName().c_str()).y)/2);
//
//		ImGui::Text("%s",m_owner->getName().c_str());
////		ImGui::SetCursorPosY(initY);
//
//		return calc;
//	}
//
//	virtual void draw_links(NodeView * ) {}
//
//	bool canConnect(Connectable * c) override {
//		if (auto node = dynamic_cast<SignalPinGui*>(c)) {
//			return m_owner->canConnect(node->getOwner());
//		}
//		return false;
//	}
//
//	void connect(Connectable * c) override {
//		if (auto node = dynamic_cast<SignalPinGui*>(c)) {
//			m_owner->connect(node->getOwner());
//		}
//	}
//
//	const std::type_info & getTypeInfo() const { return m_owner->getTypeInfo(); }
//
//
//};
//


class DataNodeGui : public BaseNodeGui, public Connectable {
public:

    class ResizeArea : public BaseNodeGui {
    public:

        ResizeArea(DataNodeGui * node)
        : m_node(node)
		, m_savedSizeApplied(false)
		{}

        virtual core::BaseNode * getNode() { return m_node->m_data; }

        void draw(NodeView * fw) override ;

        void setMinimumSize(const ImVec2 & s) {
            m_minimum_size = s;
        }

        void draw_links(NodeView * ) {}

		void resize(ImVec2 size) {
			m_size = Vec2d(size.x,size.y);
		}

		double width() { return m_size[0]; }

		double height() { return m_size[1]; }

        DataNodeGui * m_node;
        ImVec2 m_minimum_size;
		bool m_savedSizeApplied;
		Vec2d m_size;
    };

    DataNodeGui(core::BaseDataNode * node, ImColor color = ImColor(100, 20, 20))
    : m_data(node)
//    , m_input(this)
//    , m_output(this)
    , m_resize(this)
    , Color(color)
	, d_size(initParams(&d_size,Vec2d(0,0),"size","Position of the gui node"))
	{}


	void draw(NodeView * fw) override;

    void draw_links(NodeView * ) {}

    core::BaseNode * getNode() override { return m_data; }

    core::BaseDataNode * getDataNode() { return m_data; }

    void dragAction(NodeView * /*fw*/) override {
        auto pos = ed::GetNodePosition(getId());
        setPosition(pos.x,pos.y);
    }

    void resizeAction(NodeView * /*fw*/) override {}

    void selectAction(NodeView * /*fw*/) override {}

    bool canConnect(Connectable * c) override {
        if (dynamic_cast<DataLinkGui*>(c))
            return c->canConnect(this);
        return false;
    }

    void connect(Connectable * c) override {
        if (dynamic_cast<DataLinkGui*>(c))
            c->connect(this);
    }

    const std::type_info & getTypeInfo() const { return m_data->getTypeInfo(); }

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


private:
    core::BaseDataNode * m_data;
//    PinIn m_input;
//    PinOut m_output;
    ResizeArea m_resize;
    ImColor Color;
	core::Params<Vec2d> d_size;

};

}

