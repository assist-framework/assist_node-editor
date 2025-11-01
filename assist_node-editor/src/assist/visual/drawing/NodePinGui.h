#pragma once

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/visual/node-editor.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/visual/window/MainWindow.h>
#include <assist/visual/Utils.h>
#include <assist/visual/drawing/PinGui.h>

#define PIN_RIGHT_SHIFT 32

namespace assist::visual {

class NodeView;
class LinkGui;
class NodePinGui;

class LinkGui {
public:

    typedef std::shared_ptr<LinkGui> SPtr;
    typedef std::weak_ptr<LinkGui> WPtr;

    LinkGui(std::weak_ptr<GuiPinData> in,std::weak_ptr<GuiPinData> out)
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

private:
    ed::LinkId m_linkID;
    std::weak_ptr<GuiPinData> m_pinIn;
    std::weak_ptr<GuiPinData> m_pinOut;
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
                    std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui(win,wout));
                    m_internal_link_in[*it] = sptr;
                }
            }
        }
    }
}

static inline void update_connectable_output(core::BaseConnectable * c_out, std::map<core::BaseConnectable*, LinkGui::SPtr > & m_internal_link_out) {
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
                    std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui(win,wout));
                    m_internal_link_out[*it] = sptr;
                }
            }
        }
    }
}

class NodePinGui : public core::InternalData {
public :

    typedef std::shared_ptr<NodePinGui> SPtr;
    typedef std::weak_ptr<NodePinGui> WPtr;

    virtual float draw(NodeView * ,unsigned sz) = 0;

    void update_links() {
        // update_connectable_input(
    }

    void draw_links(NodeView * n) {
        for (auto it=m_internal_link_in.cbegin();it!=m_internal_link_in.cend();it++) {
            it->second->draw_link(n);
        }
        for (auto it=m_internal_link_out.cbegin();it!=m_internal_link_out.cend();it++) {
            it->second->draw_link(n);
        }
    }

    const std::map<core::BaseConnectable*, LinkGui::SPtr > & getInputLinks() { return m_internal_link_in; }

    const std::map<core::BaseConnectable*, LinkGui::SPtr > & getOutputLinks() { return m_internal_link_out; }

private:
    std::map<core::BaseConnectable*, LinkGui::SPtr > m_internal_link_in;
    std::map<core::BaseConnectable*, LinkGui::SPtr > m_internal_link_out;

};

class DataNodePin : public NodePinGui {
public:

    DataNodePin(core::BaseDataNode * node)
    : m_node(node)
    , m_pin_in(node)
    , m_pin_out(node) {}

    float draw(NodeView * fw,unsigned size) override {
        float posx = ImGui::GetCursorPosX();
        m_pin_in.draw(fw);
        ImGui::SameLine(0);
        ImGui::SetCursorPosX(posx + size - 40);
        m_pin_out.draw(fw);
        return size;
    }

    const std::type_info& getTypeInfo() const override { return m_node->getTypeInfo(); }

private:
    core::BaseDataNode * m_node;
    PinDataNode_In m_pin_in;
    PinDataNode_Out m_pin_out;
};

class DataOutPin : public NodePinGui {
public:

    typedef std::shared_ptr<DataOutPin> SPtr;

    DataOutPin(core::BaseDataOut * l)
    : m_owner(l)
    , m_pin_out(l)
    {}

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    float draw(NodeView * fw,unsigned size) override {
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

private:
    core::BaseDataOut * m_owner;
    PinDataOut m_pin_out;
};

class DataLinkInOutPin : public NodePinGui {
public:

    typedef std::shared_ptr<DataLinkInOutPin> SPtr;

    DataLinkInOutPin(core::BaseDataLinkInOut * l)
    : m_owner(l)
    , m_pin_in(l)
    , m_pin_out(l)
    {}

    float draw(NodeView * fw,unsigned size) override {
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

private:
    core::BaseDataLinkInOut * m_owner;    
    PinLinkInOut_In m_pin_in;
    PinLinkInOut_Out m_pin_out;
};

class DataLinkInPin : public NodePinGui {
public:

    typedef std::shared_ptr<DataLinkInPin> SPtr;

    DataLinkInPin(core::BaseDataLinkIn * l)
    : m_owner(l)
    , m_pin_in(l)
    {}

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    float draw(NodeView * fw,unsigned ) override {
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


private:
    core::BaseDataLinkIn * m_owner;
    PinDataLinkIn m_pin_in;
};

class DataLinkOutPin : public NodePinGui {
public:

    typedef std::shared_ptr<DataLinkOutPin> SPtr;

    DataLinkOutPin(core::BaseDataLinkOut *  l)
    : m_owner(l)
    , m_pin_out(l)
    {}

    virtual ~DataLinkOutPin () {}

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    float draw(NodeView * fw,unsigned size) override {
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

private:
    core::BaseDataLinkOut * m_owner;
    PinDataLinkOut m_pin_out;
};

class SignalOutPin : public NodePinGui {
public:
    typedef std::shared_ptr<SignalOutPin> SPtr;

    SignalOutPin(core::BaseSignalOut * l)
    : m_owner(l)
    , m_pin_out(l)
    {}

    virtual ~SignalOutPin () {}

    float draw(NodeView * fw,unsigned size) override {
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

private:
    core::BaseSignalOut * m_owner;
    PinSignalOut m_pin_out;
};

class DataListInputPin : public NodePinGui {
public:

   typedef std::shared_ptr<DataListInputPin> SPtr;

   DataListInputPin(core::BaseDataListInput * l)
   : m_owner(l)
   , m_pin_in(l)
   {}

   float draw(NodeView * fw,unsigned) override {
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

private:
   core::BaseDataListInput * m_owner;
   PinList m_pin_in;
};

class DataTaskPinGui : public NodePinGui {
public:
    DataTaskPinGui(core::BaseLocalTask * t)
    : m_task(t)
    , m_sig(t) {}

    float draw(NodeView * fw,unsigned size) override {
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(size/* - size_padding_x()*/, 0),
                ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);


        float posX = ImGui::GetCursorPosX();

        m_sig.draw(fw);
        ImGui::SameLine(0);

        double name_size = ImGui::CalcTextSize(m_task->getName()).x;

        ImGuiID id = (long) m_task;
        ImGui::PushID(id);

        // ImGui::Text("%s",m_task->getName());

        bool selected = false;
        // ImGui::SetCursorPosX(posc.x);
        ImGui::SetCursorPosX(posX + 30 + (size - name_size) * 0.5);
        ImGui::Selectable("",&selected, 0, ImVec2(name_size,0));
        ImGui::SameLine();
        // if (ImGui::IsItemHovered()) m_task_hovered = task;
        // ImGui::SetCursorPosX(posX);

        ImGui::SetCursorPosX(posX + 30 +(size - name_size) * 0.5);
        if (m_task->isValid()) ImGui::TextColored(ImVec4(0,250,0,255), "%s", m_task->getName());
        else ImGui::TextColored(ImVec4(250,0,0,255), "%s", m_task->getName());
        ImGui::PopID();



        return name_size + 30;
    }

    const std::type_info & getTypeInfo() const override { return m_task->getTypeInfo(); }

private:
    core::BaseLocalTask * m_task;
    PinTaskInSig m_sig;
};

class GroupNodePinGui : public NodePinGui {
public:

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

    void addPinInput(NodePinGui* p);

    void addPinOut(NodePinGui*p);

    bool empty() const {
        return m_pin_in.empty() && m_pin_out.empty();
    }

private:
    GroupPinIn m_pin_in;
    GroupPinOut m_pin_out;

    //use draw with name
    float draw(NodeView * ,unsigned ) override { return 0.0; }

};


}

