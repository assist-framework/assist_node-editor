#pragma once


#include <assist/core/model/Base.h>
#include <assist/core/type/Vec.h>
#include <assist/core/visual/node-editor.h>
#include <assist/core/visual/node-editor.h>

namespace assist::visual {
#define VALID_ALPHA 255
#define INVALID_ALPHA 150

class NodeView;
/// Base class to draw a node
///
class BaseNodeGui : public core::InternalDataContainer::InternalDataWithParams {
public:

    BaseNodeGui()
    : d_position(initParams(&d_position,Vec2d(0,0),"position","Position of the gui node"))
	, m_ID(this) {}

    virtual ~BaseNodeGui() {
        ed::DeselectNode(m_ID);
    }

    virtual void draw(NodeView * fw) = 0;

    virtual void draw_links(NodeView * fw) = 0;

//    virtual std::string getName() = 0;

    virtual core::BaseNode::WPtr getNode() = 0;


    inline ed::NodeId getId() { return m_ID; }

    virtual void dragAction(NodeView * /*fw*/) {}

    virtual void resizeAction(NodeView * /*fw*/) {}

    virtual void selectAction(NodeView * /*fw*/) {}

    virtual void validateConnections(NodeView * /*c*/) {}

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
		return d_position.getValue();
	}

	inline void setPosition(double x,double y) {
		d_position.setValue(Vec2d(x,y));
	}
	void setPosition(ImVec2 size) {
		d_position.setValue(Vec2d(size.x,size.y));
	}

protected:

	core::Params<Vec2d> d_position;
	ed::NodeId m_ID;
};

}

