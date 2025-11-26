#pragma once

#include "assist/core/model/Base.h"
#include "assist/core/model/tasks/TaskInputs.h"
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <assist/visual/Utils.h>
#include <assist/visual/drawing/Socket.h>
#include <assist/visual/drawing/Links.h>
#include <assist/visual/drawing/SocketSignalFactory.h>

#define PIN_RIGHT_SHIFT 32

namespace assist::visual {

class NodeView;
class LinkGui;
class NodePinGui;

class NodePinGui : public core::InternalData {
public :
    /* This may seems overkill, and it is a bit, but this is allows less invasive code elsewhere. 
     * This "shared pointer" approach is justified by the fact that not all pins know all their connections
     * so forced visibility have to be determine on LinkGui creation / destruction, 
     * but because some pins can have multiple connection, it is not a simple on/off switch.
     */
    struct Visibility {
        Visibility(bool const& v) : m_is_visible(v) {}
        Visibility& operator=(bool const& v) { m_is_visible = v; return *this; }
        operator bool& () { return m_is_visible; }
        operator bool const& () const { return m_is_visible; }
        bool* operator&() { return &m_is_visible; }
        operator bool() = delete;

        inline void lock() { ++m_connection_count; }
        inline void unlock() {
            if(m_connection_count > 0)
                --m_connection_count;
        }
        inline bool is_forced() const { return m_connection_count > 0; }

    private:
        size_t m_connection_count = 0;
        bool m_is_visible;
    } visibility;

    NodePinGui(bool is_visible = true) : visibility(is_visible) {}

    typedef std::shared_ptr<NodePinGui> SPtr;
    typedef std::weak_ptr<NodePinGui> WPtr;
    
    float draw(NodeView* node, unsigned sz) const {
        if(visibility || visibility.is_forced())
            return do_draw(node, sz);
        return 0.0;
    }

    virtual void get_links(std::vector<LinkGui*> & links) = 0;

protected:
    virtual float do_draw(NodeView * ,unsigned sz) const = 0;
};

class BaseDataNodePin : public virtual NodePinGui {
public:

    virtual BaseSocket * getDataSocket() = 0;

};

// class ParamsNodePin : public BaseDataNodePin {
// public:

//     ParamsNodePin(core::BaseParams * node, NodePinGui::Visibility const& visibility)
//     : NodePinGui(visibility)
//     , m_node(node)
//     , m_pin_in(node)
//     , m_pin_out(node) {}

//     float do_draw(NodeView * fw,unsigned size) override {
//         float posx = ImGui::GetCursorPosX();
//         m_pin_in.draw(fw);
//         ImGui::SameLine(0);
//         ImGui::SetCursorPosX(posx + size - 40);
//         m_pin_out.draw(fw);
//         return size;
//     }

//     const std::type_info& getTypeInfo() const override { return m_node->getTypeInfo(); }

//     void get_links(std::vector<LinkGui*> & links) override {
//         m_pin_in.get_links(links);
//         m_pin_out.get_links(links);
//     }

//     SocketParams_In * getInSocket() { return &m_pin_in; }

//     SocketData_Out * getOutSocket() { return &m_pin_out; }

//     BaseSocket * getDataSocket() override { return getOutSocket(); }

// private:
//     core::BaseParams * m_node;
//     SocketParams_In m_pin_in;
//     SocketData_Out m_pin_out;
// };

class DataNodePin : public BaseDataNodePin {
public:

    DataNodePin(core::BaseDataNode * node, bool is_visible = true)
    : NodePinGui(is_visible)
    , m_node(node)
    , m_pin_in(node, this)
    , m_pin_out(node, this) {}

    float do_draw(NodeView * fw,unsigned size) const override {
        float posx = ImGui::GetCursorPosX();
        m_pin_in.draw(fw);
        ImGui::SameLine(0);
        ImGui::SetCursorPosX(posx + size - 40);
        m_pin_out.draw(fw);
        return size;
    }

    const std::type_info& getTypeInfo() const override { return m_node->getTypeInfo(); }

    void get_links(std::vector<LinkGui*> & links) override {
        m_pin_in.get_links(links);
        m_pin_out.get_links(links);
    }

    SocketData_In * getInSocket() { return &m_pin_in; }

    SocketData_Out * getOutSocket() { return &m_pin_out; }

    BaseSocket * getDataSocket() override { return getOutSocket(); }

private:
    core::BaseDataNode * m_node;
    SocketData_In m_pin_in;
    SocketData_Out m_pin_out;
};

class DataOutPin : public BaseDataNodePin {
public:

    typedef std::shared_ptr<DataOutPin> SPtr;

    DataOutPin(core::BaseDataSignal * l, bool is_visible = true)
    : NodePinGui(is_visible)
    , m_owner(l)
    , m_pin_out(l, this)
    {}

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    float do_draw(NodeView * fw,unsigned size) const override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - PIN_RIGHT_SHIFT);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        m_pin_out.draw(fw);

        return calc;
    }

    void get_links(std::vector<LinkGui*> & links) override {
        m_pin_out.get_links(links);
    }

    SocketData_Out * getOutSocket() { return &m_pin_out; }

    BaseSocket * getDataSocket() override { return getOutSocket(); }

private:
    core::BaseDataSignal * m_owner;
    SocketData_Out m_pin_out;
};

class DataLinkInOutPin : public BaseDataNodePin {
public:

    typedef std::shared_ptr<DataLinkInOutPin> SPtr;

    DataLinkInOutPin(core::BaseDataLinkInOut * l, bool is_visible = true)
    : NodePinGui(is_visible)
    , m_owner(l)
    , m_pin_in(l, this)
    , m_pin_out(l, this)
    {}

    float do_draw(NodeView * fw,unsigned size) const override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float posX = ImGui::GetCursorPosX();

        // bool isConnected = owner->hasInput();

        // if (!isConnected) m_pin_in.draw(fw,false,INVALID_ALPHA);
        // else if (owner->isLocalValid()) m_pin_in.draw(fw,true,VALID_ALPHA);
        // else m_pin_in.draw(fw,isConnected,INVALID_ALPHA);
        m_pin_in.draw(fw);

        ImGui::SameLine(0);
        float calc = ImGui::CalcTextSize(owner->getName()).x;

        ImGui::SetCursorPosX(posX + (size - calc) * 0.5);
        ImGui::Text("%s",owner->getName());


        ImGui::SameLine(0);
        ImGui::SetCursorPosX(posX + size - 25);
        // if (owner->isLocalValid()) m_pin_out.draw(fw,true,INVALID_ALPHA);
        // else m_pin_out.draw(fw,true,VALID_ALPHA);
        m_pin_out.draw(fw);

        return calc;
    }

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void get_links(std::vector<LinkGui*> & links) override {
        m_pin_in.get_links(links);
        m_pin_out.get_links(links);
    }

    SocketData_In * getInSocket() { return &m_pin_in; }

    SocketData_Out * getOutSocket() { return &m_pin_out; }

    BaseSocket * getDataSocket() override { return getOutSocket(); }

private:
    core::BaseDataLinkInOut * m_owner;    
    SocketData_In m_pin_in;
    SocketData_Out m_pin_out;
};

class DataLinkInPin : public NodePinGui {
public:

    typedef std::shared_ptr<DataLinkInPin> SPtr;

    DataLinkInPin(core::BaseDataLinkIn * l, bool is_visible = true)
    : NodePinGui(is_visible)
    , m_owner(l)
    , m_pin_in(l, this)
    {}

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    float do_draw(NodeView * fw,unsigned ) const override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;

        m_pin_in.draw(fw);

        ImGui::SameLine(0);
        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());

        return calc;
    }

    void get_links(std::vector<LinkGui*> & links) override {
        m_pin_in.get_links(links);
    }

    SocketLink_In * getInSocket() { return &m_pin_in; }

private:
    core::BaseDataLinkIn * m_owner;
    SocketLink_In m_pin_in;
};

class DataLinkOutPin : public NodePinGui {
public:

    typedef std::shared_ptr<DataLinkOutPin> SPtr;

    DataLinkOutPin(core::BaseDataLinkOut *  l, bool is_visible = true)
    : NodePinGui(is_visible)
    , m_owner(l)
    , m_pin_out(l, this)
    {}

    virtual ~DataLinkOutPin () {}

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    float do_draw(NodeView * fw,unsigned size) const override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - PIN_RIGHT_SHIFT);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        m_pin_out.draw(fw);

        return calc;
    }

    void get_links(std::vector<LinkGui*> & links) override {
        m_pin_out.get_links(links);
    }

    SocketLink_Out * getOutSocket() { return &m_pin_out; }

private:
    core::BaseDataLinkOut * m_owner;
    SocketLink_Out m_pin_out;
};

class SignalOutPin : public NodePinGui {
public:
    typedef std::shared_ptr<SignalOutPin> SPtr;

    SignalOutPin(core::BaseSignalOut * l, bool is_visible = true)
    : NodePinGui(is_visible)
    , m_owner(l)
    , m_pin_out(l, this)
    {}

    virtual ~SignalOutPin () {}

    float do_draw(NodeView * fw,unsigned size) const override {
        auto owner = m_owner;
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName()).x + PIN_RIGHT_SHIFT;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName()).y)/2);

        ImGui::Text("%s",owner->getName());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        m_pin_out.draw(fw);

        return calc;
    }

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    void get_links(std::vector<LinkGui*> & links) override {
        m_pin_out.get_links(links);
    }

    SocketSignal_Out * getOutSocket() { return &m_pin_out; }

private:
    core::BaseSignalOut * m_owner;
    SocketSignal_Out m_pin_out;
};

class DataListInputPin : public NodePinGui {
public:

   typedef std::shared_ptr<DataListInputPin> SPtr;

   DataListInputPin(core::BaseDataListInput * l, bool is_visible = true)
    : NodePinGui(is_visible)
    , m_owner(l)
    , m_pin_in(l, this)
   {}

   float do_draw(NodeView * fw,unsigned) const override {
       auto owner = m_owner;
       if(!owner) return 0.0;

       float calc = ImGui::CalcTextSize(owner->getName()).x;

       m_pin_in.draw(fw);
       ImGui::SameLine(0);


       const int s_PinIconSize = 24;
       float initY = ImGui::GetCursorPosY() ;
       ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName()).y)/2);

       ImGui::Text("%s",owner->getName());
//		ImGui::SetCursorPosY(initY);

       return calc;
   }

   const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

   void get_links(std::vector<LinkGui*> & links) override {
       m_pin_in.get_links(links);
   }

   SocketList * getInSocket() { return &m_pin_in; }

private:
   core::BaseDataListInput * m_owner;
   SocketList m_pin_in;
};

class SignalInPin : public NodePinGui {
public:
    typedef std::shared_ptr<DataListInputPin> SPtr;

    SignalInPin(core::TaskInput_OnBaseSignal * l, bool is_visible = true)
    : NodePinGui(is_visible)
        , m_owner(l->getTask())
        , m_pin_in(l, this)
    {}

    float do_draw(NodeView * fw,unsigned /*size*/) const override {
        m_pin_in.draw(fw);

        return 0;
    }

    const std::type_info & getTypeInfo() const override { 
        return m_owner->getTypeInfo(); 
    }

    void get_links(std::vector<LinkGui*> & links) override {
       m_pin_in.get_links(links);
    }

    SocketSignal_In * getInSocket() {
        return &m_pin_in;
    }

private:
    core::BaseLocalTask* m_owner;
    SocketSignal_In m_pin_in;
};

class DataTaskPinGui : public NodePinGui {
public:
    DataTaskPinGui(core::BaseLocalTask * t, bool is_visible = true)
    : NodePinGui(is_visible)
    , m_task(t)
    {
        const auto & inputs = t->getPolicy()->get_inputs();
        for(uint i = 0; i < inputs.size(); ++i) {
            if(SocketSignalFactory::can_create(inputs[i]))
                m_signal_pins.push_back(new SignalInPin(dynamic_cast<core::TaskInput_OnBaseSignal*>(inputs[i]), is_visible));
        }
    }

    ~DataTaskPinGui() {
        for(SignalInPin* pin : m_signal_pins)
            delete pin;
    }

    float do_draw(NodeView * fw,unsigned size) const override {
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
        ImGui::SameLine();
        m_hovered = ImGui::IsItemHovered();

        ImGui::SetCursorPosX(posX +(size - name_size) * 0.5);
        if (m_task->isValid()) ImGui::TextColored(ImVec4(0,250,0,255), "%s", m_task->getName());
        else ImGui::TextColored(ImVec4(250,0,0,255), "%s", m_task->getName());
        ImGui::PopID();

        for(SignalInPin* pin : m_signal_pins)
            pin->draw(fw, size);

        return name_size + 30;
    }

    const std::type_info & getTypeInfo() const override { return m_task->getTypeInfo(); }

    void get_links(std::vector<LinkGui*> & links) override {
        for(SignalInPin* socket : m_signal_pins)
            socket->get_links(links);
    }

    std::vector<SocketSignal_In*> getInSocket() { 
        std::vector<SocketSignal_In*> res(m_signal_pins.size());
        std::transform(m_signal_pins.begin(), m_signal_pins.end(), res.begin(), [](SignalInPin * pin) {
            return pin->getInSocket();
        });
        return res;
    }

    std::vector<SignalInPin*> const& getSignalPins() {
        return m_signal_pins;
    }

    bool isHoovered() { return m_hovered; }

private:
    core::BaseLocalTask * m_task;
    std::vector<SignalInPin*> m_signal_pins;
    mutable bool m_hovered;
};

class GroupNodePinGui : public virtual NodePinGui {
public:
    GroupNodePinGui(bool is_visible = true)
    : NodePinGui(is_visible)
    , m_pin_in(this)
    , m_pin_out(this) {}

    float draw(NodeView * fw,const char * name,unsigned sz) {
        if (empty()) return 0.0;

        auto posc = ImGui::GetCursorPos();

        float name_size = ImGui::CalcTextSize(name).x;
        ImGui::SetCursorPosX(posc.x + (sz - name_size) * 0.5);
        ImGui::SetCursorPosY(posc.y + 5);
        ImGui::Text("%s",name);

        //fake visible pins
        float sz_in = 0.0;
        if (!m_pin_in.empty()) {
            sz_in = m_pin_in.draw_child_pins(fw,posc.x,posc.y,sz);
        }
        float py_in = ImGui::GetCursorPosY();

        float sz_out = 0.0;
        if (!m_pin_out.empty()) {
            sz_out = m_pin_out.draw_child_pins(fw,posc.x,posc.y,sz);
        }
        float py_out = ImGui::GetCursorPosY();

        ImGui::SetCursorPosY(std::max(py_in,py_out));
        ImGui::Dummy(ImVec2(0,0));

        return std::max(sz_in+sz_out,name_size+60);
    }

    // GuiPinData * getPinDataIn() override { return &m_pin_in; }

    // GuiPinData * getPinDataOut() override { return &m_pin_out; }

    const std::type_info& getTypeInfo() const override {
        return typeid(*this);
    }

    void clear_pins() {
        m_pin_in.clear_pins();
        m_pin_out.clear_pins();
    }

    void addPinInput(NodePinGui* p) {
        // m_pin_in.addPinInput



                // void addPinInput(NodePinGui* p) {
                //     m_pin_in.insert(p);
                // }

                // void addPinOut(NodePinGui*p) {
                //     m_pin_out.insert(p);
                // }

    }

    void addPinOut(NodePinGui*p) {

    }

    bool empty() const {
        return m_pin_in.empty() && m_pin_out.empty();
    }

    void get_links(std::vector<LinkGui*> & links) override {
        m_pin_in.get_links(links);
        m_pin_out.get_links(links);
    }

    SocketGroup_In * getInSocket() { return &m_pin_in; }
    SocketGroup_Out * getOutSocket() { return &m_pin_out; }

private:
    SocketGroup_In m_pin_in;
    SocketGroup_Out m_pin_out;

    //use draw with name
    float do_draw(NodeView * ,unsigned ) const override { return 0.0; }

};


}

