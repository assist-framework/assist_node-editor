#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <assist/visual/Utils.h>
#include <assist/visual/drawing/Socket.h>

#define PIN_RIGHT_SHIFT 32

namespace assist::visual {

class NodeView;
class LinkGui;
class NodePinGui;

class LinkGui {
public:

    typedef std::shared_ptr<LinkGui> SPtr;
    typedef std::weak_ptr<LinkGui> WPtr;

    LinkGui(BaseSocket * in,BaseSocket * out)
    : m_linkID(this)
    , m_pinIn(in)
    , m_pinOut(out)
    {}

    virtual ~LinkGui() {
        ed::DeleteLink(m_linkID);
    }

    void draw_link(NodeView * fw);

    void disconnect();

    ed::LinkId getId() { return m_linkID; }

    BaseSocket * getInputSocket() { return m_pinIn; }

    BaseSocket * getOutputSocket() { return m_pinOut; }

private:
    ed::LinkId m_linkID;
    BaseSocket * m_pinIn;
    BaseSocket * m_pinOut;
    unsigned m_in_flow;
    unsigned m_out_flow;
};

inline bool isInSet(core::BaseConnectable* c,std::set<core::BaseConnectable*> s) {
    for (auto it=s.cbegin();it!=s.cend();it++) {
        if (*it == c) return true;
    }
    return false;
}

static inline void update_connectable_input(core::BaseConnectable * c_in, std::map<core::BaseConnectable*, LinkGui::SPtr > & m_internal_link_in) {
#ifdef NOINPUT
    if (c_in != NULL) {
        auto & in = c_in->getInputs();

        std::vector<core::BaseConnectable *> toerase_in;
        for (auto it=m_internal_link_in.cbegin();it!=m_internal_link_in.cend();it++) {
            if (!isInSet(it->first,in))
                 toerase_in.push_back(it->first);
        }

        for (auto it=toerase_in.cbegin();it!=toerase_in.cend();it++) {
            m_internal_link_in.erase(*it);
        }

        for (auto it=in.cbegin();it!=in.cend();it++) {
            auto link = m_internal_link_in.find(*it);
            if (link == m_internal_link_in.cend()) {
                auto win = c_in->internalData().get<NodePinGui>();
                auto wout = (*it)->internalData().get<NodePinGui>();

                if (win != NULL && wout != NULL) {
                    // std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui(win,wout));
                    // m_internal_link_in[*it] = sptr;
                }
            }
        }
    }
#endif
}

static inline void update_connectable_output(core::BaseConnectable * c_out, std::map<core::BaseConnectable*, LinkGui::SPtr > & m_internal_link_out) {
#ifdef NOINPUT
    if (c_out != NULL) {
        auto & out = c_out->getOutputs();

        std::vector<core::BaseConnectable *> toerase_out;
        for (auto it=m_internal_link_out.cbegin();it!=m_internal_link_out.cend();it++) {
            if (!isInSet(it->first,out)) {
                toerase_out.push_back(it->first);
            }
        }

        for (auto it=toerase_out.cbegin();it!=toerase_out.cend();it++) {
            m_internal_link_out.erase(*it);
        }

        for (auto it=out.cbegin();it!=out.cend();it++) {
            auto link = m_internal_link_out.find(*it);
            if (link == m_internal_link_out.cend()) {
                auto win = (*it)->internalData().get<NodePinGui>();
                auto wout = c_out->internalData().get<NodePinGui>();

                if (win != NULL && wout != NULL) {
                    // std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui(win,wout));
                    // m_internal_link_out[*it] = sptr;
                }
            }
        }
    }
#endif
}

}

