#pragma once


#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/visual/FlowView.h>

#include <ros2/flow/graphics/GraphicsData.h>

namespace ros2::flow::visual {

class FlowView;

/// Base class to draw a node
///
class BaseNodeGui : public graphics::GraphicsObject::Instance {
public:

    BaseNodeGui()
    : m_ID(this) {}

    virtual ~BaseNodeGui() { }

    virtual void draw(FlowView * fw) = 0;

    virtual std::string getName() = 0;

    virtual flow::BaseNode * getNode() = 0;

    virtual void validateConnections(ConnectionsList & c) = 0;

    inline ed::NodeId getId() { return m_ID; }

    virtual void dragAction() = 0;

    virtual void resizeAction() = 0;


    static inline ImRect ImGui_GetItemRect()
    {
        return ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    }

    static inline ImRect ImRect_Expanded(const ImRect& rect, float x, float y)
    {
        auto result = rect;
        result.Min.x -= x;
        result.Min.y -= y;
        result.Max.x += x;
        result.Max.y += y;
        return result;
    }

    static BaseNodeGui * getGuiNode(FlowView * fw, ros2::flow::BaseNode * node);

protected:
    ed::NodeId m_ID;
};

}

