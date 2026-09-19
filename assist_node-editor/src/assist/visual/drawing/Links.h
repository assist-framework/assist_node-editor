#pragma once

#include <node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>

namespace assist::visual {

class NodeView;
class LinkGui;
class NodePinGui;

class LinkGui : public virtual core::Base {
public:

    typedef std::shared_ptr<LinkGui> SPtr;
    typedef std::weak_ptr<LinkGui> WPtr;

    LinkGui(BaseSocket * in,BaseSocket * out);

    ~LinkGui() override {
        ed::DeleteLink(m_linkID);
    }

    void disconnect();

    void notify_connection_to_sockets();

    ed::LinkId getId() { return m_linkID; }

    BaseSocket * getInputSocket() const { return m_pinIn; }

    BaseSocket * getOutputSocket() const { return m_pinOut; }

    void setWidth(float f) { m_width = f; }

    void setColor(const ImVec4 & c) { m_color = c; }

    float getWidth() const { return m_width; }
    ImVec4 getColor() const { return m_color; }

protected:
    ed::LinkId m_linkID;
    BaseSocket * m_pinIn;
    BaseSocket * m_pinOut;
    float m_width;
    ImVec4 m_color;
};

}
