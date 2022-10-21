#pragma once

#include <ros2/flow/model/TaskNode.h>
#include <ros2/flow/model/Links.h>
#include <external_imgui-node-editor.h>
#include <ros2/flow/visual/drawing/PinGui.h>

namespace ros2::flow::visual {

class FlowView;

class Connection {
public:
    typedef std::shared_ptr<Connection> SPtr;

    Connection(GuiPinData * in,GuiPinData * out)
    : m_in(in)
    , m_out(out)
    , m_ID(this)
    , m_valid(true) {}

    virtual ~Connection() { }

    bool equal(const GuiPinData * in,const GuiPinData * out) {
        return in == m_in && out == m_out;
    }

    const GuiPinData * getInput() { return m_in; }

    const GuiPinData * getOutput() { return m_out; }

    ed::LinkId getID() { return m_ID; }

    ed::PinId getStartPinID() { return m_in->getId(); }

    ed::PinId getEndPinID() { return m_out->getId(); }

    bool isValid() { return m_valid; }

    void invalidate() { m_valid = false; }

    void validate() { m_valid = true; }

    void disconnect() {
        std::cout << "DISCONNECT" << std::endl;
        m_in->disconnect(m_out);
    }

    void draw(FlowView * /*fw*/) {
        ImColor color_link(255,255,255);

        ed::Link(getID(),
                 getStartPinID(),
                 getEndPinID(),
                 color_link, 2.0f);
    }

private:
    GuiPinData * m_in;
    GuiPinData * m_out;
    ed::LinkId m_ID;

    bool m_valid;
};

}

