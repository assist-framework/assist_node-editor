#pragma once

#include "assist/core/model/Base.h"
#include "assist/core/model/tasks/TaskInputs.h"
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <assist/visual/Utils.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/Links.h>
#include <assist/visual/PinFactory.h>
#include <assist/visual/NodeView.h>

#define PIN_RIGHT_SHIFT 32

namespace assist::visual {

class NodeView;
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

     float do_draw(NodeView * fw,unsigned size) override {
         auto owner = m_node;
         if(!owner) return 0.0;

         float posX = ImGui::GetCursorPosX();
         float posY = ImGui::GetCursorPosY();
         auto name_size = ImGui::CalcTextSize(owner->getName());

         m_pin_in.draw(fw);

         ImGui::SameLine(0);
         ImGui::SetCursorPosY(posY + (PIN_ICON_SIZE - name_size.y)/2);
         ImGui::SetCursorPosX(posX + (size - name_size.x) * 0.5);

         ImGui::Text("%s",m_node->getName());

         ImGui::SameLine(0);
         ImGui::SetCursorPosX(posX + size - PIN_ICON_SIZE);
         ImGui::SetCursorPosY(posY);

         m_pin_out.draw(fw);

         return name_size.x + PIN_ICON_SIZE;
     }

     const std::type_info& getTypeInfo() const override { return m_node->getTypeInfo(); }

     void get_links(std::vector<LinkGui*> & links) override {
         m_pin_in.get_links(links);
         m_pin_out.get_links(links);
     }

     BaseSocket * getInSocket() { return &m_pin_in; }

     BaseSocket * getOutSocket() { return &m_pin_out; }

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

    float do_draw(NodeView * fw,unsigned size) override {
        float posx = ImGui::GetCursorPosX();
        m_pin_in.draw(fw);
        ImGui::SameLine(0);
        ImGui::SetCursorPosX(posx + size - 20);
        m_pin_out.draw(fw);
        return PIN_ICON_SIZE;
    }

    const std::type_info& getTypeInfo() const override { return m_node->getTypeInfo(); }

    void get_links(std::vector<LinkGui*> & links) override {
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
    SocketData_In m_pin_in;
    SocketData_Out m_pin_out;
};

class DataOutPin : public NodePinGui, public OutputPin {
public:

    typedef std::shared_ptr<DataOutPin> SPtr;

    DataOutPin(core::BaseDataSignal * l)
        : m_owner(l)
        , m_pin_out(l, this)
    {}

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_out.setVisibility(b);
    }

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    float do_draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - PIN_RIGHT_SHIFT);

        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (PIN_ICON_SIZE - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        m_pin_out.draw(fw);

        return calc;
    }

    void get_links(std::vector<LinkGui*> & links) override {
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

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_in.isVisible() || m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
        m_pin_out.setVisibility(b);
    }

    float do_draw(NodeView * fw,unsigned size) override {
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
        ImGui::SetCursorPosX(posX + size - PIN_ICON_SIZE);
        ImGui::SetCursorPosY(posY);

        // if (owner->isLocalValid()) m_pin_out.draw(fw,true,INVALID_ALPHA);
        // else m_pin_out.draw(fw,true,VALID_ALPHA);

        m_pin_out.draw(fw);

        return name_size.x + PIN_ICON_SIZE;
    }

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void get_links(std::vector<LinkGui*> & links) override {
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
    SocketData_In m_pin_in;
    SocketData_Out m_pin_out;
};

class DataLinkInPin : public NodePinGui, public InputPin{
public:

    typedef std::shared_ptr<DataLinkInPin> SPtr;

    DataLinkInPin(core::BaseDataLinkIn * l)
        : m_owner(l)
        , m_pin_in(l, this)
    {}

    const char * getName() const override { return m_owner->getName(); }

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    bool isVisible() const override {
        return m_pin_in.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
    }

    float do_draw(NodeView * fw,unsigned ) override {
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

    void get_links(std::vector<LinkGui*> & links) override {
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

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_out.setVisibility(b);
    }

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    float do_draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - PIN_RIGHT_SHIFT);

        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (PIN_ICON_SIZE - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        m_pin_out.draw(fw);

        return calc;
    }

    void get_links(std::vector<LinkGui*> & links) override {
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

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_out.setVisibility(b);
    }

    float do_draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x + PIN_RIGHT_SHIFT;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc);

        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (PIN_ICON_SIZE - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        m_pin_out.draw(fw);

        return calc + PIN_ICON_SIZE;
    }

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void get_links(std::vector<LinkGui*> & links) override {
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

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_in.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
    }

    float do_draw(NodeView * fw,unsigned) override {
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

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void get_links(std::vector<LinkGui*> & links) override {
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
    SocketList m_pin_in;
};

class SignalInPin : public NodePinGui, public InputPin {
public:
    typedef std::shared_ptr<DataListInputPin> SPtr;

    SignalInPin(core::TaskInput_BaseConnectable * l)
        : m_owner(l)
        , m_pin_in(l, this)
    {}

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override {
        return m_pin_in.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
    }

    float do_draw(NodeView * fw,unsigned /*size*/) override {
        auto name_size = ImGui::CalcTextSize(m_pin_in.getOwner()->getName());

        m_pin_in.draw(fw);

        ImGui::SameLine();
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (PIN_ICON_SIZE - name_size.y)/2);

        ImGui::Text("%s", m_pin_in.getOwner()->getName());

        return PIN_ICON_SIZE + name_size.x;
    }

    const std::type_info & getTypeInfo() const override {
        return m_owner->getTypeInfo();
    }

    void get_links(std::vector<LinkGui*> & links) override {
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

class DataTaskPinGui : public NodePinGui {
public:
    DataTaskPinGui(core::BaseLocalTask * t)
        : m_task(t)
    {}

    const char * getName() const override { return m_task->getName(); }

    bool isVisible() const override {
        return true;
    }

    void setVisible(bool ) override {}

    float do_draw(NodeView * fw,unsigned size) override {
        ImGui::GetWindowDrawList()->AddRectFilled(
                    ImGui::GetCursorScreenPos(),
                    ImGui::GetCursorScreenPos() + ImVec2(size/* - size_padding_x()*/, 0),
                    ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        float posX = ImGui::GetCursorPosX();

        // ImGui::SetCursorPosY(ImGui::GetCursorPosY()+5);

        double name_size = ImGui::CalcTextSize(m_task->getName()).x;

        ImGuiID id = (long) m_task;
        ImGui::PushID(id);

        // ImGui::Text("%s",m_task->getName());

        bool selected = false;
        // ImGui::SetCursorPosX(posc.x);
        ImGui::SetCursorPosX(posX + (size - name_size) * 0.5);
        ImGui::Selectable("",&selected, 0, ImVec2(name_size,0));

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            fw->draw_tool_tip(this,[this](){
                ImGui::Text("%s n_exec=%ld",core::helper::NameDecoder::decodeFullClassName(m_task->getTypeInfo()).c_str(),m_task->getNbExec());
                ImGui::Text("%s",m_task->getHelp());

                if (auto c = dynamic_cast<core::SignalContainer*>(m_task)) {
                    fill_signal_message(c);
                }

                ImGui::Text("Requirements:");
                const auto & req = m_task->get_requirements();
                for (unsigned i=0;i<req.size();i++) {
                    ImGui::Text(" - %s : %s",core::helper::NameDecoder::decodeFullClassName(req[i]->getTypeInfo()).c_str(),req[i]->toString().c_str());
                }

                ImGui::Text("Inputs:");
                for (auto in :  m_task->get_inputs()) {
                    ImGui::Text(" - %s : %s",core::helper::NameDecoder::decodeFullClassName(in->getTypeInfo()).c_str(),in->toString().c_str());
                }
            });
        }

        ImGui::SameLine();

        ImGui::SetCursorPosX(posX +(size - name_size) * 0.5);
        if (m_task->isValid()) ImGui::TextColored(ImVec4(0,250,0,255), "%s", m_task->getName());
        else ImGui::TextColored(ImVec4(250,0,0,255), "%s", m_task->getName());
        ImGui::PopID();

        float width_in = 0;
        float width_out = 0;
        if (fw->show_signals()) {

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
        }

        return std::max((float)name_size, width_in + width_out) + 30;
    }

    const std::type_info & getTypeInfo() const override { return m_task->getTypeInfo(); }

    void get_links(std::vector<LinkGui*> & links) override {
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

class InputProxyPin : public virtual NodePinGui, public InputPin {
public:
    InputProxyPin(core::BaseNodeContext::InputProxy * owner)
    : m_owner(owner) {
//        auto pin = NodeEditor::toPinGui<InputPin>(b->getInput());
//        if(pin)
//            m_socket = pin->getInSocket();
    }

    const char * getName() const override { return m_owner->getName(); }

    bool isVisible() const override { return true; }

    void setVisible(bool ) override {}

    const std::type_info& getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void get_links(std::vector<LinkGui*> & links) override {
//        m_socket->get_links(links);
//        std::vector<LinkGui*> links_copy;
//        m_socket->get_links(links_copy);
//        m_redirect_links.clear();

//        for (auto l : links_copy) {
//            if (l->getInputSocket() == m_socket) m_redirect_links.push_back(LinkGui();
//        }
//        for (auto l : m_redirect_links) links.push_back(l);
    }

    BaseSocket * getInSocket() override { return NULL; }


    Iterable<BaseSocket> input_sockets() override {
       return core::makeEmptyIterable<BaseSocket>();
    }

    Iterable<BaseSocket> output_sockets() override {
       return core::makeEmptyIterable<BaseSocket>();
    }

private:
    core::BaseNodeContext::InputProxy * m_owner;
//    BaseSocket *m_socket;
//    std::vector<LinkGui> m_redirect_links;

    float do_draw(NodeView * fw, unsigned ) override {
//        m_socket->draw(fw);
        return 0.0;
    }
};

class OutputProxyPin : public virtual NodePinGui, public OutputPin {
public:
    OutputProxyPin(core::BaseNodeContext::OutputProxy * b) {
        auto pin = NodeEditor::toPinGui<OutputPin>(b->getOutput());
        if(pin)
            m_socket = pin->getOutSocket();
    }

    const char * getName() const override { return m_socket->getName(); }

    bool isVisible() const override {
        return true;
    }

    void setVisible(bool ) override {}

    const std::type_info& getTypeInfo() const override {
        return typeid(*this);
    }

    void get_links(std::vector<LinkGui*> & links) override {
        m_socket->get_links(links);
    }

    BaseSocket * getOutSocket() override { return m_socket; }

    Iterable<BaseSocket> input_sockets() override {
       return core::makeEmptyIterable<BaseSocket>();
    }

    Iterable<BaseSocket> output_sockets() override {
       return core::makeEmptyIterable<BaseSocket>();
    }


private:
    BaseSocket *m_socket;

    float do_draw(NodeView * fw, unsigned ) override {
        m_socket->draw(fw);
        return 0.0;
    }
};

}

