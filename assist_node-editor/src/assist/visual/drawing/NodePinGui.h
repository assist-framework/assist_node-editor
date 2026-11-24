#pragma once

#include <node-editor.h>
#include <assist/core/model/Base.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <assist/visual/Utils.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/Links.h>
#include <assist/visual/NodeEditor.h>
#include <assist/visual/BaseNodeViewer.h>
#include <assist/core/model/links/Interface.h>

namespace assist::visual {

class LinkGui;
class NodePinGui;

class InputPin {
public:
    virtual BaseSocket * getInSocket() = 0;
};

class OutputPin {
public:
    virtual BaseSocket * getOutSocket() = 0;
};


class NodePinGui : public core::InternalData {
public :
    enum PinType {
        PIN_INPUT,
        PIN_OUTPUT,
        PIN_INOUT,
        PIN_TASK
    };

    typedef std::shared_ptr<NodePinGui> SPtr;
    typedef std::weak_ptr<NodePinGui> WPtr;

    virtual void buildFrame(FramePin& frame) = 0;

    virtual PinType getPinType() = 0;

    virtual Iterable<BaseSocket> input_sockets() = 0;

    virtual Iterable<BaseSocket> output_sockets() = 0;

    virtual void get_links(std::unordered_set<LinkGui*> & links) = 0;

    virtual bool isVisible() const = 0;

    bool isExplicitlyVisible() {
        for (BaseSocket* socket : input_sockets())
            if (socket && socket->isExplicitlyVisible()) return true;
        for (BaseSocket* socket : output_sockets())
            if (socket && socket->isExplicitlyVisible()) return true;
        return false;
    }

    virtual void setVisible(bool ) = 0;

    virtual const char * getName() const = 0;

};

class InterfaceNodePin : public NodePinGui, public OutputPin {
public:

    InterfaceNodePin(core::BaseDataInterface * node)
        : m_node(node)
        , m_pin_interface(node, this) {}

    bool isVisible() const override {
        return m_pin_interface.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_interface.setVisibility(b);
    }

    PinType getPinType() override { return PIN_INOUT; }

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::Interface;
        frame.outputSocket = &m_pin_interface;
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        m_pin_interface.get_links(links);
    }

    BaseSocket * getOutSocket() override { return &m_pin_interface; }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_interface);
    }

    const char * getName() const override { return m_node->getName(); }

private:
    core::BaseDataInterface * m_node;
    SocketInterface m_pin_interface;
};

class ParamsNodePin : public NodePinGui, public InputPin, public OutputPin {
public:

    ParamsNodePin(core::BaseConnectableParam * node)
        : m_node(node)
        , m_pin_in(node, this)
        , m_pin_out(node, this) {}

    bool isVisible() const override {
        return m_pin_in.isVisible() || m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
        m_pin_out.setVisibility(b);
    }

    PinType getPinType() override { return PIN_INOUT; }

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::InOutLabel;
        frame.label = m_node ? m_node->getName() : "";
        frame.inputSocket = &m_pin_in;
        frame.outputSocket = &m_pin_out;
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        m_pin_in.get_links(links);
        m_pin_out.get_links(links);
    }

    BaseSocket * getInSocket() override { return &m_pin_in; }

    BaseSocket * getOutSocket() override { return &m_pin_out; }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_in);
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_out);
    }

    const char * getName() const override { return m_node->getName(); }

private:
    core::BaseConnectableParam * m_node;
    SocketData_In m_pin_in;
    SocketData_Out m_pin_out;
};

// A DataNode is a connectable value: the left socket follows the historical
// data-in/out contract, while the right socket publishes this node's value.
// Keep the semantic socket shapes (CircleDiamond + Diamond), not a passive
// write target: DataNode-to-DataNode connections use this input connection.
class DataNodePin : public NodePinGui, public InputPin, public OutputPin {
public:
    explicit DataNodePin(core::BaseDataNode* node)
        : m_node(node), m_pin_in(node, this), m_pin_out(node, this) {}
    bool isVisible() const override { return m_pin_in.isVisible() || m_pin_out.isVisible(); }
    void setVisible(bool value) override {
        m_pin_in.setVisibility(value); m_pin_out.setVisibility(value);
    }
    PinType getPinType() override { return PIN_INOUT; }
    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::InOutLabel;
        frame.label = "value";
        frame.inputSocket = &m_pin_in; frame.outputSocket = &m_pin_out;
    }
    void get_links(std::unordered_set<LinkGui*>& links) override {
        m_pin_in.get_links(links); m_pin_out.get_links(links);
    }
    BaseSocket* getInSocket() override { return &m_pin_in; }
    BaseSocket* getOutSocket() override { return &m_pin_out; }
    Iterable<BaseSocket> input_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_in);
    }
    Iterable<BaseSocket> output_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_out);
    }
    const char* getName() const override { return m_node->getName(); }
private:
    core::BaseDataNode* m_node;
    SocketData_InOut m_pin_in;
    SocketData_Out m_pin_out;
};


class DataInPin : public NodePinGui, public InputPin {
public:

    typedef std::shared_ptr<DataInPin> SPtr;

    DataInPin(core::BaseDataSignal * l)
        : m_owner(l)
        , m_pin_in(l, this)
    {}

    PinType getPinType() override { return PIN_INPUT; }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_in.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
    }

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::InputLabel;
        frame.label = m_owner ? m_owner->getName() : "";
        frame.inputSocket = &m_pin_in;
    }

    void get_links(std::unordered_set<LinkGui*> & links) override { m_pin_in.get_links(links); }

    BaseSocket * getInSocket() override { return &m_pin_in; }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_in);
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

private:
    core::BaseDataSignal * m_owner;
    SocketData_In m_pin_in;
};

class DataOutPin : public NodePinGui, public OutputPin {
public:

    typedef std::shared_ptr<DataOutPin> SPtr;

    DataOutPin(core::BaseDataSignal * l)
        : m_owner(l)
        , m_pin_out(l, this)
    {}

    PinType getPinType() override { return PIN_OUTPUT; }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_out.setVisibility(b);
    }

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::OutputLabel;
        frame.label = m_owner ? m_owner->getName() : "";
        frame.outputSocket = &m_pin_out;
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        m_pin_out.get_links(links);
    }

    BaseSocket * getOutSocket() override { return &m_pin_out; }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_out);
    }

private:
    core::BaseDataSignal * m_owner;
    SocketData_Out m_pin_out;
};

class DataLinkInOutPin : public NodePinGui, public InputPin, public OutputPin {
public:

    typedef std::shared_ptr<DataLinkInOutPin> SPtr;

    DataLinkInOutPin(core::BaseDataLinkInOut * l)
        : m_owner(l)
        , m_pin_in(l, this)
        , m_pin_out(l, this)
    {}

    PinType getPinType() override { return PIN_INOUT; }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_in.isVisible() || m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
        m_pin_out.setVisibility(b);
    }

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::InOutLabel;
        frame.label = m_owner ? m_owner->getName() : "";
        frame.inputSocket = &m_pin_in;
        frame.outputSocket = &m_pin_out;
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        m_pin_in.get_links(links);
        m_pin_out.get_links(links);
    }

    BaseSocket * getInSocket() override { return &m_pin_in; }

    BaseSocket * getOutSocket() override { return &m_pin_out; }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_in);
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_out);
    }

private:
    core::BaseDataLinkInOut * m_owner;
    SocketData_InOut m_pin_in;
    SocketData_Out m_pin_out;
};

class DataLinkInPin : public NodePinGui, public InputPin{
public:

    typedef std::shared_ptr<DataLinkInPin> SPtr;

    DataLinkInPin(core::BaseDataLinkIn * l)
        : m_owner(l)
        , m_pin_in(l, this)
    {}

    PinType getPinType() override { return PIN_INPUT; }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_in.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
    }

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::InputLabel;
        frame.label = m_owner ? m_owner->getName() : "";
        frame.inputSocket = &m_pin_in;
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        m_pin_in.get_links(links);
    }

    BaseSocket * getInSocket() override { return &m_pin_in; }


    Iterable<BaseSocket> input_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_in);
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

private:
    core::BaseDataLinkIn * m_owner;
    SocketLink_In m_pin_in;
};

class DataLinkOutPin : public NodePinGui, public OutputPin {
public:

    typedef std::shared_ptr<DataLinkOutPin> SPtr;

    DataLinkOutPin(core::BaseDataLinkOut *  l)
        : m_owner(l)
        , m_pin_out(l, this)
    {}

    ~DataLinkOutPin () override {}

    PinType getPinType() override { return PIN_OUTPUT; }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_out.setVisibility(b);
    }

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::OutputLabel;
        frame.label = m_owner ? m_owner->getName() : "";
        frame.outputSocket = &m_pin_out;
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        m_pin_out.get_links(links);
    }

    BaseSocket * getOutSocket() override { return &m_pin_out; }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_out);
    }

private:
    core::BaseDataLinkOut * m_owner;
    SocketLink_Out m_pin_out;
};

class SignalOutPin : public NodePinGui, public OutputPin{
public:
    typedef std::shared_ptr<SignalOutPin> SPtr;

    SignalOutPin(core::BaseSignalOut * l)
        : m_owner(l)
        , m_pin_out(l, this)
    {}

    ~SignalOutPin () override {}

    PinType getPinType() override { return PIN_OUTPUT; }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_out.setVisibility(b);
    }

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::OutputLabel;
        frame.label = m_owner ? m_owner->getName() : "";
        frame.outputSocket = &m_pin_out;
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        m_pin_out.get_links(links);
    }

    BaseSocket * getOutSocket() override { return &m_pin_out; }

    Iterable<BaseSocket> input_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_out);
    }

private:
    core::BaseSignalOut * m_owner;
    SocketSignal_Out m_pin_out;
};

class DataListInputPin : public NodePinGui, public InputPin {
public:

    typedef std::shared_ptr<DataListInputPin> SPtr;

    DataListInputPin(core::BaseDataListInput * l)
        : m_owner(l)
        , m_pin_in(l, this)
    {}

    PinType getPinType() override { return PIN_INPUT; }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_in.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
    }

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::InputLabel;
        frame.label = m_owner ? m_owner->getName() : "";
        frame.inputSocket = &m_pin_in;
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        m_pin_in.get_links(links);
    }

    BaseSocket * getInSocket() override { return &m_pin_in; }


    Iterable<BaseSocket> input_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_in);
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

private:
    core::BaseDataListInput * m_owner;
    SocketListInput m_pin_in;
};

class DataListOutputPin : public NodePinGui, public OutputPin {
public:

    typedef std::shared_ptr<DataListOutputPin> SPtr;

    DataListOutputPin(core::BaseDataListOutput * l)
        : m_owner(l)
        , m_pin_output(l, this)
    {}

    PinType getPinType() override { return PIN_OUTPUT; }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_output.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_output.setVisibility(b);
    }

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::OutputLabel;
        frame.label = m_owner ? m_owner->getName() : "";
        frame.outputSocket = &m_pin_output;
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        m_pin_output.get_links(links);
    }

    BaseSocket * getOutSocket() override { return &m_pin_output; }


    Iterable<BaseSocket> input_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_output);
    }

private:
    core::BaseDataListOutput * m_owner;
    SocketListOutput m_pin_output;
};

class SignalInPin : public NodePinGui, public InputPin {
public:
    typedef std::shared_ptr<DataListInputPin> SPtr;

    SignalInPin(core::TaskInput_BaseConnectable * l)
        : m_owner(l)
        , m_pin_in(l, this)
    {}

    PinType getPinType() override { return PIN_INPUT; }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_in.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
    }

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::InputLabel;
        frame.label = m_owner ? m_owner->getName() : "";
        frame.inputSocket = &m_pin_in;
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        m_pin_in.get_links(links);
    }

    BaseSocket * getInSocket() override { return &m_pin_in; }


    Iterable<BaseSocket> input_sockets() override {
        return core::makeSingleIterable<BaseSocket>(&m_pin_in);
    }

    Iterable<BaseSocket> output_sockets() override {
        return core::makeEmptyIterable<BaseSocket>();
    }

private:
    core::TaskInput_BaseConnectable * m_owner;
    SocketSignal_In m_pin_in;
};

class TaskPinGui : public NodePinGui {
public:
    TaskPinGui(core::BaseLocalTask * t)
        : m_task(t)
    {}

    PinType getPinType() override { return PIN_TASK; }

    const char * getName() const override { return m_task->getName(); }

    bool isVisible() const override {
        return true;
    }

    void setVisible(bool ) override {}

    void buildFrame(FramePin& frame) override {
        frame.layout = FramePinLayout::Task;
        frame.label = m_task ? m_task->getName() : "";
        frame.task = m_task;
        for (auto* input : m_task->get_inputs())
            if (auto* connectable = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                frame.taskInputModels.push_back(connectable);
        for (auto* output : m_task->getOutputSignals()) frame.taskOutputModels.push_back(output);
    }

    void get_links(std::unordered_set<LinkGui*> & links) override {
        for(auto* input : m_task->get_inputs()) {
            if(auto* connectable = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                if(auto * pin = NodeEditor::toPinGui<SignalInPin>(connectable))
                    pin->get_links(links);
        }
        for(auto* output : m_task->getOutputSignals())
            if(auto * pin = NodeEditor::toPinGui<SignalOutPin>(output))
                pin->get_links(links);
    }

    Iterable<BaseSocket> input_sockets() override {
        auto res = core::makeMultiIterable<BaseSocket>();

        for (auto input: m_task->get_inputs()) {
            if(auto* connectable = dynamic_cast<core::TaskInput_BaseConnectable*>(input)) {
                if (auto pin = NodeEditor::toPinGui<SignalInPin>(connectable)) {
                    res.add(pin->input_sockets());
                }
            }
        }

        return res;
    }

    Iterable<BaseSocket> output_sockets() override {
        auto res = core::makeMultiIterable<BaseSocket>();

        for (auto output: m_task->getOutputSignals()) {
            if (auto pin = NodeEditor::toPinGui<SignalOutPin>(output)) {
                res.add(pin->output_sockets());
            }
        }

        return res;
    }

private:
    core::BaseLocalTask * m_task;
};


class BaseExternalNodePin : public NodePinGui {
public:
    enum class IconKind { Proxy, MultiplexLink, MultiplexSignal };

    class NodeExportedContainer : public NodeActionGui {
    public:
        NodeExportedContainer(BaseExternalNodePin * pin)
            : m_id(this)
            , m_pin(pin)
        {}

        void dragAction(BaseNodeViewer *, Vec2d) override {}
        void resizeAction(BaseNodeViewer * /*fw*/) override {}
        void doubleClickAction(BaseNodeViewer * /*fw*/) override {}
        void drawTreeMenu(BaseNodeViewer * ) override {}
        void menuAction(BaseNodeViewer *) override {}
        ed::NodeId getId() const override { return m_id;}
        void deleteNode() override { m_pin->deletePin(); }
        const std::type_info & getOwnerType() { return m_pin->getOwnerType(); }
        BaseExternalNodePin* pin() const { return m_pin; }


    private:
        ed::NodeId m_id;
        BaseExternalNodePin * m_pin;
    };

    class ExternalSocket : public BaseSocket {
    public:

        ExternalSocket(BaseExternalNodePin * pin)
            : BaseSocket(static_cast<NodePinGui*>(pin))
            , m_pin(pin) {}

        SocketIconKind iconKind() const override { return SocketIconKind::Circle; }

        const std::type_info& getSocketTypeInfo() const override { return m_pin->getOwnerType(); }

        bool presentationTypeColor(ImColor& color, int alpha) const override { color = m_pin->typeColor(alpha); return true; }

        SocketType type() const override { return m_pin->external_type(); }

        unsigned getNbEvent() override { return 0; }

        bool canConnect(BaseSocket * p,std::stringstream* err) override { return m_pin->external_canConnect(p,err);}

        void connect(BaseSocket * p) override { return m_pin->external_connect(p); }

        void disconnect(BaseSocket * p) override { return m_pin->external_disconnect(p); }

        void update_links() override {}

        core::BaseConnectable * getConnectable() override { return m_pin->getConnectable(); }

        core::ContainerContext * getContainerContext() override { return m_pin->external_ContainerContext(); }

        BaseSocket * realSocket() override { return m_pin->realSocket(); }

    private:
        BaseExternalNodePin * m_pin;
    };

    class InternalSocket : public BaseSocket {
    public:

        InternalSocket(BaseExternalNodePin * pin)
            : BaseSocket(static_cast<NodePinGui*>(pin))
            , m_pin(pin)
        {}

        SocketIconKind iconKind() const override { return SocketIconKind::Circle; }

        const std::type_info& getSocketTypeInfo() const override { return m_pin->getOwnerType(); }

        bool presentationTypeColor(ImColor& color, int alpha) const override { color = m_pin->typeColor(alpha); return true; }

        SocketType type() const override { return m_pin->internal_type(); }

        unsigned getNbEvent() override { return 0; }

        bool canConnect(BaseSocket * p,std::stringstream* err) override { return m_pin->internal_canConnect(p,err);}

        void connect(BaseSocket * p) override { return m_pin->internal_connect(p); }

        void disconnect(BaseSocket * p) override { return m_pin->internal_disconnect(p); }

        void update_links() override {}

        core::BaseConnectable * getConnectable() override { return m_pin->getConnectable(); }

        core::ContainerContext * getContainerContext() override { return m_pin->internal_ContainerContext(); }
    private:
        BaseExternalNodePin * m_pin;
    };

    BaseExternalNodePin()
        : m_socket_internal(this)
        , m_socket_external(this)
        , m_node(this)
    {}

    bool isVisible() const override { return true; }

    void setVisible(bool ) override {}

    void querry_deletePin() {
        ed::DeleteNode(m_node.getId());
    }

    virtual const std::type_info & getOwnerType() = 0;

    const char* getName() const override = 0;

    virtual core::BaseConnectable * getConnectable() = 0;

    virtual ed::PinKind external_PinSide() = 0;
    virtual ed::PinKind internal_PinSide() = 0;

    virtual SocketType external_type() = 0;
    virtual SocketType internal_type() = 0;

    virtual bool external_canConnect(BaseSocket * p,std::stringstream* err) = 0;
    virtual void external_connect(BaseSocket * p) = 0;
    virtual void external_disconnect(BaseSocket * p) = 0;

    virtual bool internal_canConnect(BaseSocket * p,std::stringstream* err) = 0;
    virtual void internal_connect(BaseSocket * p) = 0;
    virtual void internal_disconnect(BaseSocket * p) = 0;

    virtual core::ContainerContext * internal_ContainerContext() = 0;
    virtual core::ContainerContext * external_ContainerContext() = 0;

    virtual BaseSocket * realSocket() = 0;

    InternalSocket * getInternalSocket() { return &m_socket_internal; }

    ExternalSocket * getExternalSocket() { return &m_socket_external; }

    ed::NodeId getAnchorNodeId() const { return m_node.getId(); }

    virtual IconKind iconKind() const = 0;
    virtual ImColor typeColor(int alpha) { return type_to_color(getOwnerType(), alpha); }

protected:
    virtual void deletePin() = 0; // only call by node

    InternalSocket m_socket_internal;
    ExternalSocket m_socket_external;
    NodeExportedContainer m_node;

};



}
