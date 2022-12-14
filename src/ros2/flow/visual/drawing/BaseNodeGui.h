#pragma once


#include <ros2/flow/model/Base.h>
#include <ros2/flow/visual/FlowView.h>
#include <ros2/flow/type/Vec.h>

namespace ros2::flow::visual {

class FlowView;

/// Base class to draw a node
///
class BaseNodeGui : public flow::InternalDataWithParams {
public:

    BaseNodeGui()
    : d_position(initParams(&d_position,Vec2d(0,0),"position","Position of the gui node"))
	, m_ID(this) {}

    virtual ~BaseNodeGui() { }

    virtual void draw(FlowView * fw) = 0;

    virtual void draw_links(FlowView * fw) = 0;

//    virtual std::string getName() = 0;

    virtual flow::BaseNode * getNode() = 0;


    inline ed::NodeId getId() { return m_ID; }

    virtual void dragAction(FlowView * /*fw*/) {}

    virtual void resizeAction(FlowView * /*fw*/) {}

    virtual void selectAction(FlowView * /*fw*/) {}

    virtual void validateConnections(FlowView * /*c*/) {}

    static inline ImRect ImGui_GetItemRect() {
        return ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    }

    static inline ImRect ImRect_Expanded(const ImRect& rect, float x, float y) {
        auto result = rect;
        result.Min.x -= x;
        result.Min.y -= y;
        result.Max.x += x;
        result.Max.y += y;
        return result;
    }

    std::string getInternalDataName() { return "BaseNodeGui"; }


	const Vec2d & getPosition() {
//		std::cout<<""<<std::endl;
		return d_position.getValue();
	}



	inline void setPosition(double x,double y) {
		d_position.setValue(Vec2d(x,y));
	}
	void setPosition(ImVec2 size) {
		d_position.setValue(Vec2d(size.x,size.y));
	}



protected:

	Params<Vec2d> d_position;
	ed::NodeId m_ID;
};

}

