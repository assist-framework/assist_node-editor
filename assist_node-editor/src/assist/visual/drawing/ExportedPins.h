#pragma once

#include <node-editor.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/drawing/ResizeAreaGui.h>
#include <assist/visual/drawing/NodePinGui.h>

#include <assist/visual/imgui.h>
#include <assist/visual/drawing/ContextNodeGui.h>
#include <assist/visual/drawing/NodePinGui.h>
#include <assist/visual/drawing/BaseNodeGui.h>

#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/BlockNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/GeneralNodeGui.h>

namespace assist::visual {

class ProxyInputPin : public BaseExternalNodePin {
public:

    ProxyInputPin(core::InputProxy * s)
    : m_owner(s)
    {
        m_internal_link = std::shared_ptr<LinkGui>(new LinkGui(ProxyInputPin::realSocket(),&m_socket_internal));
        m_internal_link->setWidth(1);
        m_internal_link->setColor(ImVec4(0.1,0.1,0.1,0.6));
    }


    PinType getPinType() override { return PIN_INPUT; }

    const std::type_info & getOwnerType() override { return m_owner->getOwnerTypeInfo(); }

    core::BaseConnectable * getConnectable() override { return m_owner->getConnectable(); }

    ed::PinKind external_PinSide() override { return ed::PinKind::Input; }
    ed::PinKind internal_PinSide() override { return ed::PinKind::Output; }

    SocketType external_type() override { return INPUT; }
    SocketType internal_type() override { return OUTPUT; }

    bool external_canConnect(BaseSocket * ,std::stringstream* err) override {
        if (err) *err << "external_canConnect should nbever be called. call realSocket() instead " << std::endl;
        return false;
    }

    void external_connect(BaseSocket * ) override {
        std::cerr << "external_connect should nbever be called. call realSocket() instead" << std::endl;
    }

    void external_disconnect(BaseSocket * ) override {
        std::cerr << "external_disconnect should nbever be called call. realSocket() instead" << std::endl;
    }

    bool internal_canConnect(BaseSocket * p,std::stringstream* err) override {
        if (p->getContainerContext() != internal_ContainerContext()) return false;

        auto r = realSocket();
        if (dynamic_cast<SocketLink_In*>(r) || dynamic_cast<SocketData_InOut*>(r)  || dynamic_cast<SocketData_In*>(r) || dynamic_cast<SocketListInput*>(r)) {
            core::LinkInputMultiplexor m(this->m_owner->getNodeContext(),"multiplex");
            if (auto s = dynamic_cast<SocketData_In*>(p)) {
                return m.canMultiplex(s->getOwner(),err);
            } else if (auto s = dynamic_cast<SocketData_InOut*>(p)) {
                return m.canMultiplex(s->getOwner(),err);
            } else if (auto s = dynamic_cast<SocketLink_In*>(p)) {
                return m.canMultiplex(s->getOwner(),err);
            } else if (auto s = dynamic_cast<SocketListInput*>(p)) {
                return m.canMultiplex(s->getOwner(),err);
            }
        } else if (dynamic_cast<SocketSignal_In*>(r)) {
            core::SignalInputMultiplexor m(this->m_owner->getNodeContext(),"multiplex");
            if (auto s = dynamic_cast<SocketSignal_In*>(p)) {
                return m.canMultiplex(s->getOwner(),err);
            }
        }

        return false;
    }

    void internal_connect(BaseSocket * p) override {
        auto r = realSocket();
        if (dynamic_cast<SocketLink_In*>(r) || dynamic_cast<SocketData_In*>(r) || dynamic_cast<SocketData_InOut*>(r)  || dynamic_cast<SocketListInput*>(r)) {
            if (auto plex = m_owner->getNodeContext()->createLinkInputMultiplex("multiplex")) {
                if (auto l = dynamic_cast<core::BaseDataLinkIn*>(getConnectable())) plex->addMultiplex(l);
                else if (auto l = dynamic_cast<core::BaseDataSignal*>(getConnectable())) plex->addMultiplex(l);
                else if (auto l = dynamic_cast<core::BaseDataListInput*>(getConnectable())) plex->addMultiplex(l);

                if (auto l = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) plex->addMultiplex(l);
                else if (auto l = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) plex->addMultiplex(l);
                else if (auto l = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) plex->addMultiplex(l);
            }
        } else if (dynamic_cast<SocketSignal_In*>(r)) {
            if (auto plex = m_owner->getNodeContext()->createSignalInputMultiplex("multiplex")) {
                if (auto l = dynamic_cast<core::TaskInput_BaseConnectable*>(getConnectable())) plex->addMultiplex(l);
                if (auto l = dynamic_cast<core::TaskInput_BaseConnectable*>(p->getConnectable())) plex->addMultiplex(l);
            }
        }
    }

    void internal_disconnect(BaseSocket * ) override { m_owner->unExport(); }

    core::ContainerContext * internal_ContainerContext() override { return m_owner->getNodeContext(); }
    core::ContainerContext * external_ContainerContext() override { return m_owner->getConnectable()->getConnectableOwner()->getContainerContext(); }

    Iterable<BaseSocket> input_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_external); }

    Iterable<BaseSocket> output_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_internal); }

    void get_links(std::unordered_set<LinkGui*> & links) override { links.insert(m_internal_link.get());}

    const char * getName() const override { return m_owner->getName(); }



    BaseSocket * realSocket() override {
        auto pin = NodeEditor::toPinGui(m_owner->getConnectable());
        if (pin) {
            for (auto s : pin->input_sockets()) {
                if (s->type() == INPUT) return s;
            }
        }
        return NULL;
    }

    IconKind iconKind() const override { return IconKind::Proxy; }

    core::InputProxy * get_proxy() { return m_owner; }

protected:
    core::InputProxy * m_owner;
    std::shared_ptr<LinkGui> m_internal_link;

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::External;
    }

    void deletePin() override { m_owner->unExport(); }
};

class ProxyOutputPin : public BaseExternalNodePin {
public:

    ProxyOutputPin(core::OutputProxy * s)
    : m_owner(s)
    {
        m_internal_link = std::shared_ptr<LinkGui>(new LinkGui(&m_socket_internal,ProxyOutputPin::realSocket()));
        m_internal_link->setWidth(1);
        m_internal_link->setColor(ImVec4(0.1,0.1,0.1,0.6));
    }

    PinType getPinType() override { return PIN_OUTPUT; }

    const std::type_info & getOwnerType() override { return m_owner->getOwnerTypeInfo(); }

    core::BaseConnectable * getConnectable() override { return m_owner->getConnectable(); }

    ed::PinKind external_PinSide() override { return ed::PinKind::Output; }
    ed::PinKind internal_PinSide() override { return ed::PinKind::Input; }

    SocketType external_type() override { return OUTPUT; }
    SocketType internal_type() override { return INPUT; }


    bool external_canConnect(BaseSocket * ,std::stringstream* err) override {
        if (err) *err << "external_canConnect should nbever be called. call realSocket()instead" << std::endl;
        return false;
    }

    void external_connect(BaseSocket * ) override {
        std::cerr << "external_connect should nbever be called. call realSocket() instead" << std::endl;
    }

    void external_disconnect(BaseSocket * ) override {
        std::cerr << "external_disconnect should nbever be called. call realSocket() instead " << std::endl;
    }

    bool internal_canConnect(BaseSocket * p,std::stringstream* err) override {
        auto r = realSocket();
        if (dynamic_cast<SocketLink_Out*>(r)) {
            core::LinkOutputMultiplexor m(this->m_owner->getNodeContext(),"multiplex");
            if (auto s = dynamic_cast<SocketLink_Out*>(p)) {
                return m.canMultiplex(s->getOwner(),err);
            }
        } else if (dynamic_cast<SocketSignal_In*>(r)) {
            core::SignalOutputMultiplexor m(this->m_owner->getNodeContext(),"multiplex");
            if (auto s = dynamic_cast<SocketSignal_Out*>(p)) {
                return m.canMultiplex(s->getOwner(),err);
            }
        }
        return false;
    }

    void internal_connect(BaseSocket * p) override {
        auto r = realSocket();
        if (dynamic_cast<SocketLink_Out*>(r)) {
            if (auto plex = m_owner->getNodeContext()->createLinkOutputMultiplex("multiplex")) {
                if (auto l = dynamic_cast<core::BaseDataLinkOut*>(getConnectable())) plex->addMultiplex(l);
                if (auto l = dynamic_cast<core::BaseDataLinkOut*>(p->getConnectable())) plex->addMultiplex(l);
            }
        } else if (dynamic_cast<SocketSignal_Out*>(r)) {
            if (auto plex = m_owner->getNodeContext()->createSignalOutputMultiplex("multiplex")) {
                if (auto l = dynamic_cast<core::BaseSignalOut*>(getConnectable())) plex->addMultiplex(l);
                if (auto l = dynamic_cast<core::BaseSignalOut*>(p->getConnectable())) plex->addMultiplex(l);
            }
        }
    }

    void internal_disconnect(BaseSocket * ) override {
        m_owner->unExport();
    }

    core::ContainerContext * internal_ContainerContext() override { return m_owner->getNodeContext(); }
    core::ContainerContext * external_ContainerContext() override { return m_owner->getConnectable()->getConnectableOwner()->getContainerContext(); }

    Iterable<BaseSocket> input_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_internal); }

    Iterable<BaseSocket> output_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_external); }

    void get_links(std::unordered_set<LinkGui*> & links) override { links.insert(m_internal_link.get()); }

    const char * getName() const override { return m_owner->getName(); }



    BaseSocket * realSocket() override {
        auto pin = NodeEditor::toPinGui(m_owner->getConnectable());
        if (pin) {
            for (auto s : pin->output_sockets()) {
                if (s->type() == OUTPUT) return s;
            }
        }
        return NULL;
    }

    IconKind iconKind() const override { return IconKind::Proxy; }

    core::OutputProxy* get_proxy() { return m_owner; }

protected:
    core::OutputProxy * m_owner;
    std::shared_ptr<LinkGui> m_internal_link;

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::External;
    }

    void deletePin() override { m_owner->unExport(); }

};

class MultiplexLinkPinInput : public BaseExternalNodePin {
public:

    MultiplexLinkPinInput(core::BaseMultiplexorLinkInputAccessor * s)
    : m_owner(s)
    {}

    PinType getPinType() override { return PIN_INPUT; }

    const std::type_info & getOwnerType() override { return m_owner->getOwnerTypeInfo(); }

    core::BaseConnectable * getConnectable() override { return NULL; }

    ed::PinKind external_PinSide() override { return ed::PinKind::Input; }
    ed::PinKind internal_PinSide() override { return ed::PinKind::Output; }

    SocketType external_type() override { return INPUT; }
    SocketType internal_type() override { return OUTPUT; }

    bool external_canConnect(BaseSocket * p,std::stringstream* err) override {
        if (auto s = dynamic_cast<SocketData_Out*>(p)) {
            return m_owner->canConnect(s->getOwner(),err);
        }
        return false;
    }

    void external_connect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketData_Out*>(p)) {
            m_owner->connect(s->getOwner());
        }
    }
    void external_disconnect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketData_Out*>(p)) {
            m_owner->disconnect(s->getOwner());
        }
    }

    bool internal_canConnect(BaseSocket * p,std::stringstream* err) override {
        if (auto s = dynamic_cast<SocketData_InOut*>(p)) {
            return m_owner->canMultiplex(s->getOwner(),err);
        } else if (auto s = dynamic_cast<SocketData_In*>(p)) {
            return m_owner->canMultiplex(s->getOwner(),err);
        } else if (auto s = dynamic_cast<SocketLink_In*>(p)) {
            return m_owner->canMultiplex(s->getOwner(),err);
        } else if (auto s = dynamic_cast<SocketListInput*>(p)) {
            return m_owner->canMultiplex(s->getOwner(),err);
        }

        return false;
    }

    void internal_connect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketData_InOut*>(p)) {
            m_owner->addMultiplex(s->getOwner());
        } else if (auto s = dynamic_cast<SocketData_In*>(p)) {
            m_owner->addMultiplex(s->getOwner());
        } else if (auto s = dynamic_cast<SocketLink_In*>(p)) {
            m_owner->addMultiplex(s->getOwner());
        } else if (auto s = dynamic_cast<SocketListInput*>(p)) {
            m_owner->addMultiplex(s->getOwner());
        }
    }

    void internal_disconnect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketData_InOut*>(p)) {
            m_owner->delMultiplex(s->getOwner());
        } else if (auto s = dynamic_cast<SocketData_In*>(p)) {
            m_owner->delMultiplex(s->getOwner());
        } else if (auto s = dynamic_cast<SocketLink_In*>(p)) {
            m_owner->delMultiplex(s->getOwner());
        } else if (auto s = dynamic_cast<SocketListInput*>(p)) {
            m_owner->delMultiplex(s->getOwner());
        }
    }

    bool isMultiplexed(BaseSocket * p) {
        if (auto s = dynamic_cast<SocketData_InOut*>(p)) {
            return m_owner->isMultiplexed(s->getOwner());
        } else if (auto s = dynamic_cast<SocketData_In*>(p)) {
            return m_owner->isMultiplexed(s->getOwner());
        } else if (auto s = dynamic_cast<SocketLink_In*>(p)) {
            return m_owner->isMultiplexed(s->getOwner());
        } else if (auto s = dynamic_cast<SocketListInput*>(p)) {
            return m_owner->isMultiplexed(s->getOwner());
        }
        return false;
    }

    core::ContainerContext * internal_ContainerContext() override { return m_owner->getNodeContext(); }

    core::ContainerContext * external_ContainerContext() override { return m_owner->getNodeContext()->getParent(); }

    core::BaseMultiplexorLinkInputAccessor * getMultiplex() const { return m_owner; }

    Iterable<BaseSocket> input_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_external); }

    Iterable<BaseSocket> output_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_internal); }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        auto group_gui = NodeEditor::toGui<ContextNodeGui>(m_owner->getNodeContext());
        if (! group_gui) return;

        std::unordered_set<BaseSocket*> multiplexed;
        for (auto s : group_gui->all_input_sockets()) {
            if (isMultiplexed(s)) {
                multiplexed.insert(s);
            }
        }

        // Remove_if sur m_internal_link
        m_internal_link.erase(
            std::remove_if(
                m_internal_link.begin(),
                m_internal_link.end(),
                [&multiplexed](const std::shared_ptr<LinkGui>& link) {
                    return multiplexed.find(link->getOutputSocket()) == multiplexed.end();
                }
            ),
            m_internal_link.end()
        );

        for (auto socket : multiplexed) {
            auto it = std::find_if(
                m_internal_link.begin(),
                m_internal_link.end(),
                [socket](const std::shared_ptr<LinkGui> & link) {
                    return link->getOutputSocket() == socket;
                }
            );

            if (it == m_internal_link.end()) {
                std::shared_ptr<LinkGui> sptr(new LinkGui(&m_socket_internal,socket));
                sptr->setWidth(1);
                sptr->setColor(ImVec4(0.1,0.1,0.1,0.6));
                m_internal_link.emplace_back(sptr);
            }
        }

        for (auto & l : m_internal_link) {
            links.insert(l.get());
        }
    }



    const char * getName() const override { return getMultiplex()->getName(); }

    IconKind iconKind() const override { return IconKind::MultiplexLink; }

    BaseSocket * realSocket() override { return &m_socket_external; }

protected:
    core::BaseMultiplexorLinkInputAccessor * m_owner;
    std::vector<std::shared_ptr<LinkGui> > m_internal_link;

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::External;
    }

    void deletePin() override { m_owner->unexport(); }
};

class MultiplexLinkPinOutput : public BaseExternalNodePin {
public:

    MultiplexLinkPinOutput(core::BaseMultiplexorLinkOutputAccessor * s)
    : m_owner(s)
    {}

    PinType getPinType() override { return PIN_OUTPUT; }

    const std::type_info & getOwnerType() override { return m_owner->getOwnerTypeInfo(); }

    core::BaseConnectable * getConnectable() override { return NULL; }

    ed::PinKind external_PinSide() override { return ed::PinKind::Output; }
    ed::PinKind internal_PinSide() override { return ed::PinKind::Input; }

    SocketType external_type() override { return OUTPUT; }
    SocketType internal_type() override { return INPUT; }

    bool external_canConnect(BaseSocket * p,std::stringstream* err) override {
        if (auto s = dynamic_cast<SocketData_InOut*>(p)) {
            return m_owner->canConnect(s->getOwner(),err);
        }
        return false;
    }

    void external_connect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketData_InOut*>(p)) {
            m_owner->connect(s->getOwner());
        }
    }

    void external_disconnect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketData_InOut*>(p)) {
            m_owner->disconnect(s->getOwner());
        }
    }

    bool internal_canConnect(BaseSocket * p,std::stringstream* err) override {
        if (auto s = dynamic_cast<SocketLink_Out*>(p)) {
            return m_owner->canMultiplex(s->getOwner(),err);
        }
        return false;
    }

    void internal_connect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketLink_Out*>(p)) {
            m_owner->addMultiplex(s->getOwner());
        }
    }

    void internal_disconnect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketLink_Out*>(p)) {
            m_owner->delMultiplex(s->getOwner());
        }
    }

    bool isMultiplexed(BaseSocket * p) {
        if (auto s = dynamic_cast<SocketLink_Out*>(p)) {
            return m_owner->isMultiplexed(s->getOwner());
        }
        return false;
    }

    core::ContainerContext * internal_ContainerContext() override { return m_owner->getNodeContext(); }

    core::ContainerContext * external_ContainerContext() override { return m_owner->getNodeContext()->getParent(); }

    core::BaseMultiplexorLinkOutputAccessor * getMultiplex() const { return m_owner; }

    Iterable<BaseSocket> input_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_internal); }

    Iterable<BaseSocket> output_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_external); }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        auto group_gui = NodeEditor::toGui<ContextNodeGui>(m_owner->getNodeContext());
        if (! group_gui) return;

        std::unordered_set<BaseSocket*> multiplexed;
        for (auto s : group_gui->all_output_sockets()) {
            if (isMultiplexed(s)) {
                multiplexed.insert(s);
            }
        }

        // Remove_if sur m_internal_link
        m_internal_link.erase(
            std::remove_if(
                m_internal_link.begin(),
                m_internal_link.end(),
                [&multiplexed](const std::shared_ptr<LinkGui>& link) {
                    return multiplexed.find(link->getOutputSocket()) == multiplexed.end();
                }
            ),
            m_internal_link.end()
        );

        for (auto socket : multiplexed) {
            auto it = std::find_if(
                m_internal_link.begin(),
                m_internal_link.end(),
                [socket](const std::shared_ptr<LinkGui> & link) {
                    return link->getOutputSocket() == socket;
                }
            );

            if (it == m_internal_link.end()) {
                std::shared_ptr<LinkGui> sptr(new LinkGui(&m_socket_internal,socket));
                sptr->setWidth(1);
                sptr->setColor(ImVec4(0.1,0.1,0.1,0.6));
                m_internal_link.emplace_back(sptr);
            }
        }

        for (auto & l : m_internal_link) {
            links.insert(l.get());
        }
    }

    const char * getName() const override { return getMultiplex()->getName(); }



    IconKind iconKind() const override { return IconKind::MultiplexLink; }

    BaseSocket * realSocket() override { return &m_socket_external; }

protected:
    core::BaseMultiplexorLinkOutputAccessor * m_owner;
    std::vector<std::shared_ptr<LinkGui> > m_internal_link;

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::External;
    }

    void deletePin() override { m_owner->unexport(); }
};

class MultiplexSignalPinInput : public BaseExternalNodePin {
public:

    MultiplexSignalPinInput(core::BaseMultiplexorSignalInputAccessor * s)
    : m_owner(s)
    {}

    PinType getPinType() override { return PIN_INPUT; }

    const std::type_info & getOwnerType() override { return m_owner->getOwnerTypeInfo(); }

    core::BaseConnectable * getConnectable() override { return NULL; }

    ed::PinKind external_PinSide() override { return ed::PinKind::Input; }
    ed::PinKind internal_PinSide() override { return ed::PinKind::Output; }

    SocketType external_type() override { return INPUT; }
    SocketType internal_type() override { return OUTPUT; }

    bool external_canConnect(BaseSocket * p,std::stringstream* err) override {
        if (auto s = dynamic_cast<SocketSignal_Out*>(p)) {
            return m_owner->canConnect(s->getOwner()->getSignal(),err);
        } else if (auto s = dynamic_cast<SocketData_Out*>(p)) {
            for (auto signal : s->getOwner()->getSignals())
                if (m_owner->canConnect(signal, err)) return true;
        }

        return false;
    }

    void external_connect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketSignal_Out*>(p)) {
            m_owner->connect(s->getOwner()->getSignal());
        } else if (auto s = dynamic_cast<SocketData_Out*>(p)) {
            for (auto signal : s->getOwner()->getSignals())
                m_owner->connect(signal);
        }
    }

    void external_disconnect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketSignal_Out*>(p)) {
            m_owner->disconnect(s->getOwner()->getSignal());
        } else if (auto s = dynamic_cast<SocketData_Out*>(p)) {
            for (auto signal : s->getOwner()->getSignals())
                m_owner->disconnect(signal);
        }
    }

    bool internal_canConnect(BaseSocket * p,std::stringstream* err) override {
        if (auto s = dynamic_cast<SocketSignal_In*>(p)) {
            return m_owner->canMultiplex(s->getOwner(),err);
        }
        return false;
    }

    void internal_connect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketSignal_In*>(p)) {
            m_owner->addMultiplex(s->getOwner());
        }
    }

    void internal_disconnect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketSignal_In*>(p)) {
            m_owner->delMultiplex(s->getOwner());
        }
    }

    bool isMultiplexed(BaseSocket * p) {
        if (auto s = dynamic_cast<SocketSignal_In*>(p)) {
            return m_owner->isMultiplexed(s->getOwner());
        }
        return false;
    }

    core::ContainerContext * internal_ContainerContext() override { return m_owner->getNodeContext(); }

    core::ContainerContext * external_ContainerContext() override { return m_owner->getNodeContext()->getParent(); }

    core::BaseMultiplexorSignalInputAccessor * getMultiplex() const { return m_owner; }

    Iterable<BaseSocket> input_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_external); }

    Iterable<BaseSocket> output_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_internal); }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        auto group_gui = NodeEditor::toGui<ContextNodeGui>(m_owner->getNodeContext());
        if (! group_gui) return;

        std::unordered_set<BaseSocket*> multiplexed;
        for (auto s : group_gui->all_input_sockets()) {
            if (isMultiplexed(s)) {
                multiplexed.insert(s);
            }
        }

        // Remove_if sur m_internal_link
        m_internal_link.erase(
            std::remove_if(
                m_internal_link.begin(),
                m_internal_link.end(),
                [&multiplexed](const std::shared_ptr<LinkGui>& link) {
                    return multiplexed.find(link->getOutputSocket()) == multiplexed.end();
                }
            ),
            m_internal_link.end()
        );

        for (auto socket : multiplexed) {
            auto it = std::find_if(
                m_internal_link.begin(),
                m_internal_link.end(),
                [socket](const std::shared_ptr<LinkGui> & link) {
                    return link->getOutputSocket() == socket;
                }
            );

            if (it == m_internal_link.end()) {
                std::shared_ptr<LinkGui> sptr(new LinkGui(&m_socket_internal,socket));
                sptr->setWidth(1);
                sptr->setColor(ImVec4(0.1,0.1,0.1,0.6));
                m_internal_link.emplace_back(sptr);
            }
        }

        for (auto & l : m_internal_link) {
            links.insert(l.get());
        }
    }



    const char * getName() const override { return getMultiplex()->getName(); }

    IconKind iconKind() const override { return IconKind::MultiplexSignal; }

    BaseSocket * realSocket() override { return &m_socket_external; }

protected:
    core::BaseMultiplexorSignalInputAccessor * m_owner;
    std::vector<std::shared_ptr<LinkGui> > m_internal_link;

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::External;
    }

    void deletePin() override { m_owner->unexport(); }
};

class MultiplexSignalPinOutput : public BaseExternalNodePin {
public:

    MultiplexSignalPinOutput(core::BaseMultiplexorSignalOutputAccessor * s)
    : m_owner(s)
    {}

    PinType getPinType() override { return PIN_OUTPUT; }

    const std::type_info & getOwnerType() override { return m_owner->getOwnerTypeInfo(); }

    core::BaseConnectable * getConnectable() override { return NULL; }

    ed::PinKind external_PinSide() override { return ed::PinKind::Output; }
    ed::PinKind internal_PinSide() override { return ed::PinKind::Input; }

    SocketType external_type() override { return OUTPUT; }
    SocketType internal_type() override { return INPUT; }

    bool external_canConnect(BaseSocket * p,std::stringstream* err) override {
        if (auto s = dynamic_cast<SocketSignal_In*>(p)) {
            return m_owner->canConnect(s->getOwner(),err);
        }
        return false;
    }

    void external_connect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketSignal_In*>(p)) {
            m_owner->connect(s->getOwner());
        }
    }

    void external_disconnect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketSignal_In*>(p)) {
            m_owner->disconnect(s->getOwner());
        }
    }

    bool internal_canConnect(BaseSocket * p,std::stringstream* err) override {
        if (auto s = dynamic_cast<SocketSignal_Out*>(p)) {
            return m_owner->canMultiplex(s->getOwner(),err);
        }
        return false;
    }

    void internal_connect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketSignal_Out*>(p)) {
            m_owner->addMultiplex(s->getOwner());
        }
    }

    void internal_disconnect(BaseSocket * p) override {
        if (auto s = dynamic_cast<SocketSignal_Out*>(p)) {
            m_owner->delMultiplex(s->getOwner());
        }
    }

    bool isMultiplexed(BaseSocket * p) {
        if (auto s = dynamic_cast<SocketSignal_Out*>(p)) {
            return m_owner->isMultiplexed(s->getOwner());
        }
        return false;
    }

    core::ContainerContext * internal_ContainerContext() override { return m_owner->getNodeContext(); }

    core::ContainerContext * external_ContainerContext() override { return m_owner->getNodeContext()->getParent(); }

    core::BaseMultiplexorSignalOutputAccessor * getMultiplex() const { return m_owner; }

    Iterable<BaseSocket> input_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_internal); }

    Iterable<BaseSocket> output_sockets() override { return core::makeSingleIterable<BaseSocket>(&m_socket_external); }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        auto group_gui = NodeEditor::toGui<ContextNodeGui>(m_owner->getNodeContext());
        if (! group_gui) return;

        std::unordered_set<BaseSocket*> multiplexed;
        for (auto s : group_gui->all_output_sockets()) {
            if (isMultiplexed(s)) {
                multiplexed.insert(s);
            }
        }

        // Remove_if sur m_internal_link
        m_internal_link.erase(
            std::remove_if(
                m_internal_link.begin(),
                m_internal_link.end(),
                [&multiplexed](const std::shared_ptr<LinkGui>& link) {
                    return multiplexed.find(link->getOutputSocket()) == multiplexed.end();
                }
            ),
            m_internal_link.end()
        );

        for (auto socket : multiplexed) {
            auto it = std::find_if(
                m_internal_link.begin(),
                m_internal_link.end(),
                [socket](const std::shared_ptr<LinkGui> & link) {
                    return link->getOutputSocket() == socket;
                }
            );

            if (it == m_internal_link.end()) {
                std::shared_ptr<LinkGui> sptr(new LinkGui(&m_socket_internal,socket));
                sptr->setWidth(1);
                sptr->setColor(ImVec4(0.1,0.1,0.1,0.6));
                m_internal_link.emplace_back(sptr);
            }
        }

        for (auto & l : m_internal_link) {
            links.insert(l.get());
        }
    }

    const char * getName() const override { return getMultiplex()->getName(); }



    IconKind iconKind() const override { return IconKind::MultiplexSignal; }

    BaseSocket * realSocket() override { return &m_socket_external; }

protected:
    core::BaseMultiplexorSignalOutputAccessor * m_owner;
    std::vector<std::shared_ptr<LinkGui> > m_internal_link;

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::External;
    }

    void deletePin() override { m_owner->unexport(); }
};

}
