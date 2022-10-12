#pragma once


#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/visual/FlowView.h>


namespace ros2::flow::visual {

class FlowView;

/// Base class to draw a node
///
class BaseNodeGui : public flow::InternalDataContainer::InternalData {
public:

    BaseNodeGui()
    : m_ID(this) {}

    virtual ~BaseNodeGui() { }

    virtual void draw(FlowView * fw) = 0;

    virtual std::string getName() = 0;

    static BaseNodeGui * getGuiData(flow::BaseNode * node);

    virtual flow::BaseNode * getNode() = 0;

    virtual void validateConnections(ConnectionsList & c) = 0;

    inline ed::NodeId getId() { return m_ID; }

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

protected:
    ed::NodeId m_ID;
};

}

