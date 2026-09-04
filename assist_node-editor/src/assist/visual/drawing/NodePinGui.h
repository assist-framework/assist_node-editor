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

    float draw(BaseNodeViewer* fw, unsigned sz) {
        if (! isVisible()) return 0.0;
        return do_draw(fw, sz);
    }

    virtual PinType getPinType() = 0;

    virtual Iterable<BaseSocket> input_sockets() = 0;

    virtual Iterable<BaseSocket> output_sockets() = 0;

    virtual void get_links(std::unordered_set<LinkGui*> & links) = 0;

    virtual bool isVisible() const = 0;

    virtual void setVisible(bool ) = 0;

    virtual const char * getName() const = 0;

protected:

    virtual float do_draw(BaseNodeViewer * ,unsigned sz) = 0;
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

    float do_draw(BaseNodeViewer * fw,unsigned /*size*/) override {
        m_pin_interface.draw(fw);
        return PIN_ICON_SIZE;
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

    float do_draw(BaseNodeViewer * fw,unsigned size) override {
        auto owner = m_node;
        if(!owner) return 0.0;

        float posX = ImGui::GetCursorPosX();
        float posY = ImGui::GetCursorPosY();
        auto name_size = ImGui::CalcTextSize(owner->getName());

        m_pin_in.draw(fw);

        ImGui::SetCursorPosX(posX + (size - name_size.x) * 0.5);
        ImGui::SetCursorPosY(posY + (PIN_ICON_SIZE - name_size.y)/2);

        ImGui::Text("%s",m_node->getName());

        ImGui::SameLine(0);
        ImGui::SetCursorPosX(posX + size - PIN_ICON_SIZE - size_padding_x());
        ImGui::SetCursorPosY(posY);

        m_pin_out.draw(fw);

        return name_size.x + PIN_ICON_SIZE;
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

class DataNodePin : public NodePinGui, public InputPin, public OutputPin {
public:

    DataNodePin(core::BaseDataNode * node)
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

    float do_draw(BaseNodeViewer * fw,unsigned size) override {
        float posx = ImGui::GetCursorPosX();
        m_pin_in.draw(fw);
        ImGui::SameLine(0);
        ImGui::SetCursorPosX(posx + size - 20);
        m_pin_out.draw(fw);
        return PIN_ICON_SIZE;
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
    core::BaseDataNode * m_node;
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

    float do_draw(BaseNodeViewer * fw,unsigned ) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;

        m_pin_in.draw(fw);

        ImGui::SameLine(0);

        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (PIN_ICON_SIZE - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());

        return calc;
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

    float do_draw(BaseNodeViewer * fw,unsigned size) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;
        auto px = ImGui::GetCursorPosX() - PIN_ICON_SIZE - size_padding_x();
        auto py = ImGui::GetCursorPosY() ;

        ImGui::SetCursorPosX(px + size - calc);
        ImGui::SetCursorPosY(py + (PIN_ICON_SIZE - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        ImGui::SetCursorPosX(px + size);
        ImGui::SetCursorPosY(py);
        m_pin_out.draw(fw);

        return calc;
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

    float do_draw(BaseNodeViewer * fw,unsigned size) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float posX = ImGui::GetCursorPosX();
        float posY = ImGui::GetCursorPosY();
        auto name_size = ImGui::CalcTextSize(owner->getName());

        // bool isConnected = owner->hasInput();

        // if (!isConnected) m_pin_in.draw(fw,false,INVALID_ALPHA);
        // else if (owner->isLocalValid()) m_pin_in.draw(fw,true,VALID_ALPHA);
        // else m_pin_in.draw(fw,isConnected,INVALID_ALPHA);

        
        m_pin_in.draw(fw);

        ImGui::SameLine(0);
        ImGui::SetCursorPosY(posY + (PIN_ICON_SIZE - name_size.y)/2);
        ImGui::SetCursorPosX(posX + (size - name_size.x) * 0.5);

        ImGui::Text("%s",owner->getName());

        ImGui::SameLine(0);
        ImGui::SetCursorPosX(posX + size - PIN_ICON_SIZE - size_padding_x());
        ImGui::SetCursorPosY(posY);

        // if (owner->isLocalValid()) m_pin_out.draw(fw,true,INVALID_ALPHA);
        // else m_pin_out.draw(fw,true,VALID_ALPHA);

        m_pin_out.draw(fw);

        return name_size.x + PIN_ICON_SIZE;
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

    float do_draw(BaseNodeViewer * fw,unsigned ) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;

        m_pin_in.draw(fw);

        ImGui::SameLine(0);
        
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (PIN_ICON_SIZE - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());

        return calc;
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

    virtual ~DataLinkOutPin () {}

    PinType getPinType() override { return PIN_OUTPUT; }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_out.setVisibility(b);
    }

    float do_draw(BaseNodeViewer * fw,unsigned size) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;

        auto px = ImGui::GetCursorPosX() - PIN_ICON_SIZE - size_padding_x();
        auto py = ImGui::GetCursorPosY() ;

        ImGui::SetCursorPosX(px + size - calc);
        ImGui::SetCursorPosY(py + (PIN_ICON_SIZE - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        ImGui::SetCursorPosX(px + size);
        ImGui::SetCursorPosY(py);
        m_pin_out.draw(fw);

        return calc;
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

    virtual ~SignalOutPin () {}

    PinType getPinType() override { return PIN_OUTPUT; }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_out.setVisibility(b);
    }

    float do_draw(BaseNodeViewer * fw,unsigned size) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;

        auto px = ImGui::GetCursorPosX() - PIN_ICON_SIZE - size_padding_x();
        auto py = ImGui::GetCursorPosY() ;

        ImGui::SetCursorPosX(px + size - calc);
        ImGui::SetCursorPosY(py + (PIN_ICON_SIZE - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        ImGui::SetCursorPosX(px + size);
        ImGui::SetCursorPosY(py);
        m_pin_out.draw(fw);

        return calc + PIN_ICON_SIZE;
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

    float do_draw(BaseNodeViewer * fw,unsigned) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;

        m_pin_in.draw(fw);
        ImGui::SameLine(0);

        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (PIN_ICON_SIZE - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        //		ImGui::SetCursorPosY(initY);

        return calc;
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

    float do_draw(BaseNodeViewer * fw,unsigned size) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;

        auto px = ImGui::GetCursorPosX() - PIN_ICON_SIZE - size_padding_x();
        auto py = ImGui::GetCursorPosY() ;

        ImGui::SetCursorPosX(px + size - calc);
        ImGui::SetCursorPosY(py + (PIN_ICON_SIZE - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        ImGui::SetCursorPosX(px + size);
        ImGui::SetCursorPosY(py);
        m_pin_output.draw(fw);

        return calc + PIN_ICON_SIZE;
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

    float do_draw(BaseNodeViewer * fw,unsigned /*size*/) override {
        auto name_size = ImGui::CalcTextSize(m_pin_in.getOwner()->getName());

        m_pin_in.draw(fw);

        ImGui::SameLine();
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (PIN_ICON_SIZE - name_size.y)/2);

        ImGui::Text("%s", m_pin_in.getOwner()->getName());

        return PIN_ICON_SIZE + name_size.x;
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

    float do_draw(BaseNodeViewer * fw,unsigned size) override {
        float posX = ImGui::GetCursorPosX();

        double name_size = ImGui::CalcTextSize(m_task->getName()).x;

        ImGuiID id = (long) m_task;
        ImGui::PushID(id);

        // ImGui::Text("%s",m_task->getName());

        bool selected = false;
        // ImGui::SetCursorPosX(posc.x);
        ImGui::SetCursorPosX(posX + (size - name_size) * 0.5);
        ImGui::Selectable("",&selected, 0, ImVec2(name_size,0));

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {

            fw->draw_tool_tip(m_task,[this](){
                ImGui::PushTextWrapPos(ImGui::GetFontSize() * 40.0f); // ~35 caractères

                ImGui::Text("%s", core::helper::NameDecoder::decodeFullName(typeid(*m_task)).c_str());
                ImGui::Text("Executions: %ld", m_task->getNbExec());
                ImGui::Text("%s",m_task->getHelp());

                if (!m_task->isTaskValid()) {
                    std::stringstream ss;
                    m_task->valididtyInfo(&ss);
                    ImGui::Text("Why this task is unavailable:\n%s", ss.str().c_str());
                }

                ImGui::Separator();
                if (auto c = dynamic_cast<core::SignalContainer*>(m_task)) {
                    fill_signal_message(c);
                }

                ImGui::Text("Requirements:");
                for (auto r : m_task->get_requirements()) {
                    ImGui::Text(" - %s",r->toString().c_str());
                }

                ImGui::Text("Inputs:");
                for (auto in :  m_task->get_inputs()) {
                    ImGui::Text(" - %s",in->toString().c_str());
                }

                ImGui::PopTextWrapPos();
            });
        }

        ImGui::SameLine();

        ImGui::SetCursorPosX(posX +(size - name_size) * 0.5);
        if (m_task->isTaskValid()) ImGui::TextColored(ImVec4(0,250,0,255), "%s", m_task->getName());
        else ImGui::TextColored(ImVec4(250,0,0,255), "%s", m_task->getName());
        ImGui::PopID();

        float width_in = 0;
        float width_out = 0;

        auto py = ImGui::GetCursorPosY();
        ImGui::Dummy(ImVec2(0,0));

        for(auto* input : m_task->get_inputs())
            if(auto* connectable = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                if(auto* pin = NodeEditor::toPinGui<SignalInPin>(connectable))
                    width_in = std::max(width_in, pin->draw(fw, size));

        auto pos_y_in = ImGui::GetCursorPosY();

        ImGui::SetCursorPosY(py);
        ImGui::Dummy(ImVec2(0,0));
        for (auto link : m_task->getOutputSignals()) {
            NodePinGui * data_link = NodeEditor::toPinGui(link);
            if(!data_link) continue;
            width_out = std::max(width_out, data_link->draw(fw,size));
        }

        auto pos_y_out = ImGui::GetCursorPosY();

        ImGui::SetCursorPosY(std::max(pos_y_in, pos_y_out));
        ImGui::Dummy(ImVec2(0, 0));

        return std::max((float)name_size, width_in + width_out) + 30;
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
        void menuAction(BaseNodeViewer * fw) override { m_pin->menuAction(fw); }
        ed::NodeId getId() const override { return m_id;}
        void deleteNode() override { m_pin->deletePin(); }
        const std::type_info & getOwnerType() { return m_pin->getOwnerType(); }


    private:
        ed::NodeId m_id;
        BaseExternalNodePin * m_pin;
    };

    class ExternalSocket : public BaseSocket {
    public:

        ExternalSocket(BaseExternalNodePin * pin)
            : BaseSocket(pin)
            , m_pin(pin) {}

        void drawExported() const {
            if (!NodeEditor::registerPinId(getId(), "ExternalSocket::drawExported"))
                return;
            ed::BeginPin(getId(), m_pin->external_PinSide());
            ImGui::Dummy(ImVec2(PIN_ICON_SIZE*0.5,PIN_ICON_SIZE));
            ed::EndPin();
        }

        void drawIcon() const override {}

        const std::type_info& getSocketTypeInfo() const override { return m_pin->getOwnerType(); }

        SocketType type() const override { return m_pin->external_type(); }

        unsigned getNbEvent() override { return 0; }

        void print_insight() override {
            BaseSocket* socket = m_pin->realSocket();
            if (socket && socket != this)
                socket->print_insight();
            else
                m_pin->print_insight();
        }

        bool canConnect(BaseSocket * p,std::stringstream* err) override { return m_pin->external_canConnect(p,err);}

        void connect(BaseSocket * p) override { return m_pin->external_connect(p); }

        void disconnect(BaseSocket * p) override { return m_pin->external_disconnect(p); }

        void update_links() override {}

        core::BaseConnectable * getConnectable() override { return m_pin->getConnectable(); }

        void menuAction(BaseNodeViewer * fw) override { m_pin->menuAction(fw); }

        core::ContainerContext * getContainerContext() override { return m_pin->external_ContainerContext(); }

        BaseSocket * realSocket() override { return m_pin->realSocket(); }

    private:
        BaseExternalNodePin * m_pin;
    };

    class InternalSocket : public BaseSocket {
    public:

        InternalSocket(BaseExternalNodePin * pin)
            : BaseSocket(pin)
            , m_pin(pin)
        {}

        void drawExported() const {
            // ed::PinKind::Output
            if (!NodeEditor::registerPinId(getId(), "InternalSocket::drawExported"))
                return;
            ed::BeginPin(getId(), m_pin->internal_PinSide());
            ImGui::Dummy(ImVec2(PIN_ICON_SIZE*0.5,PIN_ICON_SIZE));
            ed::EndPin();
        }

        void drawIcon() const override {}

        const std::type_info& getSocketTypeInfo() const override { return m_pin->getOwnerType(); }

        SocketType type() const override { return m_pin->internal_type(); }

        unsigned getNbEvent() override { return 0; }

        void print_insight() override {
            BaseSocket* socket = m_pin->realSocket();
            if (socket && socket != this)
                socket->print_insight();
            else
                m_pin->print_insight();
        }

        bool canConnect(BaseSocket * p,std::stringstream* err) override { return m_pin->internal_canConnect(p,err);}

        void connect(BaseSocket * p) override { return m_pin->internal_connect(p); }

        void disconnect(BaseSocket * p) override { return m_pin->internal_disconnect(p); }

        void update_links() override {}

        core::BaseConnectable * getConnectable() override { return m_pin->getConnectable(); }

        void menuAction(BaseNodeViewer * fw) override { m_pin->menuAction(fw); }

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

    virtual void print_insight() = 0;

    virtual const char* getName() const override = 0;

    virtual void menuAction(BaseNodeViewer* fw) = 0;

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

    virtual void draw_expanded(BaseNodeViewer * fw, float x,float y) {
        if (!begin_draw_node(x,y))
            return;
        draw(fw,0);
        end_draw_node();
    }

    virtual float draw_grouped(BaseNodeViewer * fw, float x, bool is_input) {
        auto text_size = ImGui::CalcTextSize(m_socket_internal.getName());
        auto pos = ImGui::GetCursorPos();

        if(!is_input) {
            ImGui::SetCursorPos(pos + ImVec2(x - text_size.x - PIN_ICON_SIZE - size_padding_x(), 0.5f * text_size[1]));
            ImGui::Text("%s", m_socket_internal.getName());
            ImGui::SameLine();
            // ImGui::SetCursorPos(pos + ImVec2{x + text_size[0], 0});
        }
        draw(fw,0);
        if(is_input) {
            ImGui::SameLine();
            ImGui::SetCursorPos(pos + ImVec2{PIN_ICON_SIZE, 0.5f * text_size[1]});
            ImGui::Text("%s", m_socket_internal.getName());
        }

        return text_size.x + PIN_ICON_SIZE + size_padding_x();
    }

    InternalSocket * getInternalSocket() { return &m_socket_internal; }

    ExternalSocket * getExternalSocket() { return &m_socket_external; }

    ed::NodeId getAnchorNodeId() const { return m_node.getId(); }

    virtual void drawIcon() = 0;

protected:
    virtual void deletePin() = 0; // only call by node

    InternalSocket m_socket_internal;
    ExternalSocket m_socket_external;
    NodeExportedContainer m_node;

    bool begin_draw_node(float x,float y) {
        if (!NodeEditor::registerNodeId(m_node.getId(), "external pin node"))
            return false;
        // ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(1.0f,0.9f,0.8f,0.8f));
        ed::PushStyleColor(ed::StyleColor_GroupBorder, ImColor(0, 0, 0, 0));
        ed::PushStyleColor(ed::StyleColor_GroupBg, ImColor(0, 0, 0, 0));
        ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 1);
        ed::PushStyleVar(ed::StyleVar_PinBorderWidth,0);
        ed::PushStyleVar(ed::StyleVar_NodePadding,ImVec4(1,1,1,1));
        ed::PushStyleVar(ed::StyleVar_NodeRounding,3);
        ed::PushStyleVar(ed::StyleVar_PinBorderWidth,0);

        ed::BeginNode(m_node.getId()); // ID décalé pour éviter collision
        ed::SetNodePosition(m_node.getId(), ImVec2(x, y));
        return true;
    }

    void end_draw_node() {
        ed::EndNode();
        // ed::PopStyleColor();

        ed::PopStyleColor();
        ed::PopStyleColor();
        ed::PopStyleVar();
        ed::PopStyleVar();
        ed::PopStyleVar();
        ed::PopStyleVar();
        ed::PopStyleVar();
    }
};



}
