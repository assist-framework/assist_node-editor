#pragma once


#include <assist/core/model/Base.h>
#include <assist/core/type/Vec.h>
#include <assist/core/visual/node-editor.h>
#include <assist/core/visual/node-editor.h>
#include <assist/core/helper/XmlLoader.h>

namespace assist::visual {
#define VALID_ALPHA 255
#define INVALID_ALPHA 150

class NodeView;
/// Base class to draw a node
///
class BaseNodeGui : public core::InternalDataContainer::InternalDataWithParams {
public:

    BaseNodeGui()
    : m_ID(this) {}

    virtual ~BaseNodeGui() {
        ed::DeselectNode(m_ID);
    }

    virtual void draw(unsigned cid, NodeView * fw) = 0;

    virtual void draw_links(unsigned cid, NodeView * fw) = 0;

    virtual core::BaseNode::WPtr getNode() = 0;

    inline ed::NodeId getId() const { return m_ID; }

    virtual void dragAction(unsigned /*cid*/,NodeView * /*fw*/) {}

    virtual void resizeAction(unsigned /*cid*/,NodeView * /*fw*/) {}

    virtual void selectAction(NodeView * /*fw*/) {}

    virtual void validateConnections(NodeView * /*c*/) {}

    virtual void setPosition(unsigned cid,double x,double y) = 0;

    virtual Vec2d getPosition(unsigned cid) const = 0;

    virtual Vec2d getSize(unsigned cid) const = 0;

    static inline ImRect ImGui_GetItemRect() {
        return ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
    }

    virtual void addToContext(unsigned cid) = 0;

    virtual void delToContext(unsigned cid) = 0;

    static inline ImRect ImRect_Expanded(const ImRect& rect, float x, float y) {
        auto result = rect;
        result.Min.x -= x;
        result.Min.y -= y;
        result.Max.x += x;
        result.Max.y += y;
        return result;
    }

    std::string getInternalDataName() { return "BaseNodeGui"; }

protected:
    ed::NodeId m_ID;
};

}

