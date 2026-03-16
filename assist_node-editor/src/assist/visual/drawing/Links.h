#pragma once

#include <assist/visual/node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>

#define PIN_RIGHT_SHIFT 32

namespace assist::visual {

class NodeView;
class LinkGui;
class NodePinGui;

class LinkGui {
public:

    typedef std::shared_ptr<LinkGui> SPtr;
    typedef std::weak_ptr<LinkGui> WPtr;

    LinkGui(BaseSocket * in,BaseSocket * out);

    virtual ~LinkGui() {
        ed::DeleteLink(m_linkID);
    }

    void draw_link(NodeView * fw);

    void disconnect();

    void notify_connection_to_sockets();

    ed::LinkId getId() { return m_linkID; }

    BaseSocket * getInputSocket() const { return m_pinIn; }

    BaseSocket * getOutputSocket() const { return m_pinOut; }

    void setWidth(float f) { m_width = f; }

    void setColor(const ImVec4 & c) { m_color = c; }

protected:
    ed::LinkId m_linkID;
    BaseSocket * m_pinIn;
    BaseSocket * m_pinOut;
    float m_width;
    ImVec4 m_color;
};

}

