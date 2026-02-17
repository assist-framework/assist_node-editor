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

// class ParamsNodePin : {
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

    BaseSocket * getInSocket() override { return &m_pin_in; }

    BaseSocket * getOutSocket() override { return &m_pin_out; }

    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
        sockets.push_back(&m_pin_in);
        sockets.push_back(&m_pin_out);
    }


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

    bool isVisible() const override {
        return m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_out.setVisibility(b);
    }

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    float do_draw(NodeView * fw,unsigned size) const override {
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

    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
        sockets.push_back(&m_pin_out);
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

    bool isVisible() const override {
        return m_pin_in.isVisible() || m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
        m_pin_out.setVisibility(b);
    }

    float do_draw(NodeView * fw,unsigned size) const override {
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

    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
        sockets.push_back(&m_pin_in);
        sockets.push_back(&m_pin_out);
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

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    bool isVisible() const override {
        return m_pin_in.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
    }

    float do_draw(NodeView * fw,unsigned ) const override {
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

    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
        sockets.push_back(&m_pin_in);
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

    bool isVisible() const override {
        return m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_out.setVisibility(b);
    }

    const std::type_info & getTypeInfo() const override { return m_owner->getTypeInfo(); }

    float do_draw(NodeView * fw,unsigned size) const override {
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

    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
        sockets.push_back(&m_pin_out);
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

    bool isVisible() const override {
        return m_pin_out.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_out.setVisibility(b);
    }

    float do_draw(NodeView * fw,unsigned size) const override {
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

    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
        sockets.push_back(&m_pin_out);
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

    bool isVisible() const override {
        return m_pin_in.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
    }

    float do_draw(NodeView * fw,unsigned) const override {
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

    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
        sockets.push_back(&m_pin_in);
    }

private:
    core::BaseDataListInput * m_owner;
    SocketList m_pin_in;
};

class SignalInPin : public NodePinGui, public InputPin {
public:
    typedef std::shared_ptr<DataListInputPin> SPtr;

    SignalInPin(core::TaskInput_BaseConnectable * l)
        : m_owner(l->getTask())
        , m_pin_in(l, this)
    {}

    bool isVisible() const override {
        return m_pin_in.isVisible();
    }

    void setVisible(bool b) override {
        m_pin_in.setVisibility(b);
    }

    float do_draw(NodeView * fw,unsigned /*size*/) const override {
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

    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
        sockets.push_back(&m_pin_in);
    }

private:
    core::BaseLocalTask* m_owner;
    SocketSignal_In m_pin_in;
};

class DataTaskPinGui : public NodePinGui {
public:
    DataTaskPinGui(core::BaseLocalTask * t)
        : m_task(t)
    {}

    bool isVisible() const override {
        return true;
    }

    void setVisible(bool ) override {}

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

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) {
            ImGui::SetNextWindowPos(ed::CanvasToScreen(ImGui::GetMousePos()));
            ImGui::BeginTooltip();

            ImGui::Text("%s n_exec=%d",core::helper::NameDecoder::decodeFullClassName(m_task->getTypeInfo()).c_str(),m_task->getNbExec());
            ImGui::Text("%s",m_task->getHelp());

            if (auto c = dynamic_cast<core::SignalContainer*>(task)) {
                fill_signal_message(msg,c);
            }

            msg << "Requirements:" << std::endl;
            const auto & req = task->get_requirements();
            for (unsigned i=0;i<req.size();i++) {
                msg << " -" << core::helper::NameDecoder::decodeFullClassName(req[i]->getTypeInfo()) << ": " << req[i]->toString() << std::endl;
            }

            msg << "Inputs:" << std::endl;
            const auto & inputs = task->get_inputs();
            for (unsigned i=0;i<inputs.size();i++) {
                msg << " -" << core::helper::NameDecoder::decodeFullClassName(inputs[i]->getTypeInfo()) << ": " <<inputs[i]->toString() << std::endl;
            }

            ImVec2 testSize = ImGui::CalcTextSize(msg.str().c_str());
            float padding = ImGui::GetTextLineHeight() ;

            ImGui::GetWindowDrawList()->AddRectFilled(ImGui::GetMousePos() + ImVec2(5, -5) + ImVec2(0, -testSize.y - padding), ImGui::GetMousePos() + ImVec2(testSize.x+padding,0) + ImVec2(5, -5) ,
                                                      ImColor(122, 86, 153), padding*0.2);
            ImGui::GetWindowDrawList()->AddText(ImGui::GetMousePos()+ ImVec2(5, -5) + ImVec2(padding*0.5 , -testSize.y-padding*0.5),ImColor(255,255,255),msg.str().c_str() );


            ImGui::Separator();
            ImGui::EndTooltip();
        }

        ImGui::SameLine();
        m_hovered = ImGui::IsItemHovered();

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
            for (auto it=m_task->getOutputSignals().cbegin();it!=m_task->getOutputSignals().cend();it++) {
                core::BaseSignalOut * link = *it;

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

    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
        for(auto* input : m_task->get_inputs()) {
            if(auto* connectable = dynamic_cast<core::TaskInput_BaseConnectable*>(input))
                if(auto * pin = NodeEditor::toPinGui<SignalInPin>(connectable))
                    pin->gather_sockets(sockets);
        }
        for(auto* output : m_task->getOutputSignals())
            if(auto * pin = NodeEditor::toPinGui<SignalOutPin>(output))
                pin->gather_sockets(sockets);
    }

    bool isHoovered() { return m_hovered; }

private:
    core::BaseLocalTask * m_task;
    mutable bool m_hovered;
};

class BlockInputPin : public virtual NodePinGui, public InputPin {
public:
    BlockInputPin(core::BlockNode::BlockInput* b) {
        auto pin = NodeEditor::toPinGui<InputPin>(b->getInput());
        if(pin)
            m_socket = pin->getInSocket();
    }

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

    BaseSocket * getInSocket() override { return m_socket; }

    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
        sockets.push_back(m_socket);
    }

private:
    BaseSocket *m_socket;

    float do_draw(NodeView * fw, unsigned ) const override {
        m_socket->draw(fw);
        return 0.0;
    }
};

class BlockOutputPin : public virtual NodePinGui, public OutputPin {
public:
    BlockOutputPin(core::BlockNode::BlockOutput* b) {
        auto pin = NodeEditor::toPinGui<OutputPin>(b->getOutput());
        if(pin)
            m_socket = pin->getOutSocket();
    }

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

    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
        sockets.push_back(m_socket);
    }

private:
    BaseSocket *m_socket;

    float do_draw(NodeView * fw, unsigned ) const override {
        m_socket->draw(fw);
        return 0.0;
    }
};


class GroupNodePinGui : public NodePinGui {
public:

    struct OrderedGroupPin {
        BaseSocket* pin_initial;
        BaseSocket* pin_group;
        float y_connection;
    } ;

    bool isVisible() const override { return true; }

    void setVisible(bool ) override {}

    const std::type_info& getTypeInfo() const override {
        return typeid(*this);
    }

    void get_links(std::vector<LinkGui*> & /*links*/) override {
        // m_socket->get_links(links);
    }

    void gather_sockets(std::vector<BaseSocket*> & sockets) override {
        for (auto it = m_external_pins_in.cbegin();it!=m_external_pins_in.cend();) {
            sockets.push_back(it->second.get());
        }
        for (auto it = m_external_pins_out.cbegin();it!=m_external_pins_out.cend();) {
            sockets.push_back(it->second.get());
        }
    }


    float compute_y_connected(BaseSocket* internal,const std::vector<LinkGui*>& links) {
        auto* ctx =
            reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(
                ed::GetCurrentEditor());

        float sum = 0.0;
        int count = 0;

        for (LinkGui* link : links)
        {
            // internal -> external
            if (link->getInputSocket() == internal &&
                is_internal_socket(link->getOutputSocket()) == -1)
            {
                auto* pin = ctx->FindPin(link->getOutputSocket()->getId());
                if (!pin) continue;

                ImRect b = pin->GetBounds();
                sum += (b.Min.y + b.Max.y) * 0.5;
                ++count;
            }

            // external -> internal
            if (link->getOutputSocket() == internal &&
                is_internal_socket(link->getInputSocket()) == -1)
            {
                auto* pin = ctx->FindPin(link->getInputSocket()->getId());
                if (!pin) continue;

                ImRect b = pin->GetBounds();
                sum += (b.Min.y + b.Max.y) * 0.5;
                ++count;
            }
        }

        // aucun lien externe → on le pousse en bas
        return count ? (sum / count) : DBL_MAX;
    }

    void clean_links(BaseSocket * s) {
        for (auto it=m_redirect_links.begin();it!=m_redirect_links.end();) {
            LinkGui * l = it->second.get();
            if (l->getInputSocket() == s || l->getOutputSocket() == s) it = m_redirect_links.erase(it);
            else it++;
        }
    }

    void sync_external_pins(const std::vector<LinkGui*> & links) {
        std::set<BaseSocket*> external_sockets_in;
        std::set<BaseSocket*> external_sockets_out;

        for (unsigned i=0;i<links.size();i++) {
            auto * link = links[i];

            auto it_in = is_internal_socket(link->getInputSocket());
            auto it_out = is_internal_socket(link->getOutputSocket());
            const bool is_external_in = it_in == -1;
            const bool is_external_out = it_out == -1;

            if (! is_external_in && is_external_out) {
                if (! link->getInputSocket()->type()) external_sockets_in.insert(link->getInputSocket());
                else external_sockets_out.insert(link->getInputSocket());
            } else if (is_external_in && ! is_external_out) {
                if (! link->getOutputSocket()->type()) external_sockets_in.insert(link->getOutputSocket());
                else external_sockets_out.insert(link->getOutputSocket());
            }
        }

        for (auto it = m_external_pins_in.begin();it!=m_external_pins_in.end();) {
            if (external_sockets_in.find(it->first) == external_sockets_in.cend()) {
                clean_links(it->second.get());
                it = m_external_pins_in.erase(it);
            } else it++;
        }

        for (auto it = m_external_pins_out.begin();it!=m_external_pins_out.end();) {
            if (external_sockets_out.find(it->first) == external_sockets_out.cend()) {
                clean_links(it->second.get());
                it = m_external_pins_out.erase(it);
            } else it++;
        }

        for (auto it = external_sockets_in.begin();it!=external_sockets_in.end();it++) {
            if (m_external_pins_in.find(*it) == m_external_pins_in.cend()) {
                m_external_pins_in[*it] = std::shared_ptr<GroupSocketIn>(new GroupSocketIn(*it,this));;
            }
        }

        for (auto it = external_sockets_out.begin();it!=external_sockets_out.end();it++) {
            if (m_external_pins_out.find(*it) == m_external_pins_out.cend()) {
                m_external_pins_out[*it] = std::shared_ptr<GroupSocketOut>(new GroupSocketOut(*it,this));
            }
        }

        m_external_in_order.clear();
        m_external_out_order.clear();

        for (auto it = m_external_pins_in.begin();it!=m_external_pins_in.end();it++) {
            m_external_in_order.push_back({it->first, it->second.get(),compute_y_connected(it->first,links)});
        }

        for (auto it = m_external_pins_out.begin();it!=m_external_pins_out.end();it++) {
            m_external_out_order.push_back({it->first, it->second.get(),compute_y_connected(it->first,links)});
        }

        // sort inputs
        std::sort(m_external_in_order.begin(), m_external_in_order.end(),
          [&](const OrderedGroupPin & a, const OrderedGroupPin & b) { return a.y_connection < b.y_connection; });

        // sort outputs
        std::sort(m_external_out_order.begin(), m_external_out_order.end(),
          [&](const OrderedGroupPin & a, const OrderedGroupPin & b) { return a.y_connection < b.y_connection; });
    }

    void draw_link_redirect(ed::PinId pid1,ed::PinId pid2,const ImColor & c) {
        auto pin1 = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindPin(pid1);
        auto pin2 = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindPin(pid2);
        if (pin1 == NULL || pin2==NULL) return;

        ImRect bounds1 = pin1->GetBounds(); // ou pin->m_Bounds
        ImRect bounds2 = pin2->GetBounds(); // ou pin->m_Bounds
        ImVec2 p0((bounds1.Min.x + bounds1.Max.x) * 0.5f,(bounds1.Min.y + bounds1.Max.y) * 0.5f);
        ImVec2 p1((bounds2.Min.x + bounds2.Max.x) * 0.5f,(bounds2.Min.y + bounds2.Max.y) * 0.5f);

        // Contrôle pour une courbe Bezier
        float dx = (p1.x - p0.x) * 0.5f; // distance horizontale pour les tangentes
        ImVec2 p0_ctrl = ImVec2(p0.x + dx, p0.y);
        ImVec2 p1_ctrl = ImVec2(p1.x - dx, p1.y);

        ImDrawList* drawList = ImGui::GetWindowDrawList();
        drawList->AddBezierCubic(
            p0, p0_ctrl, p1_ctrl, p1,
            c,
            3.0f,
            32 // segments
        );
    }

    void draw_redirect() {
        for (auto it = m_external_pins_in.cbegin();it!=m_external_pins_in.cend();it++) {
            if (ed::GetHoveredPin() == it->first->getId() || ed::GetHoveredPin() == it->second->getId() || it->second->isSelected()) {
                draw_link_redirect(it->first->getId(),it->second->getId(),ImColor(255,0,0,255));
            }
        }

        for (auto it = m_external_pins_out.cbegin();it!=m_external_pins_out.cend();it++) {
            if (ed::GetHoveredPin() == it->first->getId() || ed::GetHoveredPin() == it->second->getId() || it->second->isSelected()) {
                draw_link_redirect(it->second->getId(),it->first->getId(),ImColor(255,0,0,255));
            }
        }
    }

    bool is_alive_link(LinkGui* link, const std::vector<LinkGui*>& links) {
        return std::find(links.begin(), links.end(), link) != links.end();
    }

    int is_internal_socket(BaseSocket* s) {
        for (unsigned i=0;i<m_internal_sockets.size();i++) {
            if (m_internal_sockets[i] == s) return i;
        }
        return -1;
    }

    void redirect_links(std::vector<LinkGui*> & links) {
        for (auto it = m_redirect_links.begin(); it != m_redirect_links.end(); ) {
            if (! is_alive_link(it->first,links)) it = m_redirect_links.erase(it);
            else ++it;
        }

        for (unsigned i=0;i<links.size();i++) {
            auto * link = links[i];

            auto it_in = is_internal_socket(link->getInputSocket());
            auto it_out = is_internal_socket(link->getOutputSocket());
            const bool is_external_in = it_in == -1;
            const bool is_external_out = it_out == -1;

            if (! is_external_in && is_external_out) {
                auto it = m_redirect_links.find(link);

                if (it == m_redirect_links.end()) {
                    BaseSocket * in = m_external_pins_in[m_internal_sockets[it_in]].get();
                    BaseSocket * out = link->getOutputSocket();

                    std::shared_ptr<LinkGui> l(new LinkGui(in,out));
                    m_redirect_links[link] = l;
                    links[i] = l.get();
                } else {
                    if (m_external_pins_in.find(m_internal_sockets[it_in]) == m_external_pins_in.cend()) m_redirect_links.erase(it);
                    else links[i] = it->second.get();
                }
            } else if (is_external_in && ! is_external_out) {
                auto it = m_redirect_links.find(link);

                if (it == m_redirect_links.end()) {
                    BaseSocket * in = link->getInputSocket();
                    BaseSocket * out = m_external_pins_out[m_internal_sockets[it_out]].get();

                    std::shared_ptr<LinkGui> l(new LinkGui(in,out));
                    m_redirect_links[link] = l;
                    links[i] = l.get();
                } else {
                    if (m_external_pins_out.find(m_internal_sockets[it_out]) == m_external_pins_out.cend())  m_redirect_links.erase(it);
                    else links[i] = it->second.get();
                }
            }
        }
    }

    std::vector<BaseSocket *> & getInternalSockets() { return m_internal_sockets; }

    float calc_input_size() {
        float res = 0.0;
        for (auto it = m_external_pins_in.cbegin();it!=m_external_pins_in.cend();it++) {
            float sz = ImGui::CalcTextSize(it->first->getPinName()).x;
            res = std::max(res,sz);
        }
        return res + 40;
    }

    float calc_output_size() {
        float res = 0.0;
        for (auto it = m_external_pins_out.cbegin();it!=m_external_pins_out.cend();it++) {
            float sz = ImGui::CalcTextSize(it->first->getPinName()).x;
            res = std::max(res,sz);
        }
        return res + 40;
    }

    void draw_input(NodeView * fw) {
        if (m_external_in_order.empty()) {
            ImGui::Dummy(ImVec2(0,0));
            return;
        }

        for (auto it = m_external_in_order.cbegin();it!=m_external_in_order.cend();it++) {
            (*it).pin_initial->draw(fw);
            ImGui::SameLine();
            ImGui::Text("%s",(*it).pin_initial->getPinName());
        }

    }

    void draw_output(NodeView * fw, float sz_x) {
        if (m_external_out_order.empty()) {
            ImGui::Dummy(ImVec2(0,0));
            return;
        }

        float px = ImGui::GetCursorPosX();
        for (auto it = m_external_out_order.cbegin();it!=m_external_out_order.cend();it++) {
            float sz = ImGui::CalcTextSize((*it).pin_initial->getPinName()).x;
            ImGui::SetCursorPosX(px + sz_x - sz - 40);
            ImGui::Text("%s",(*it).pin_initial->getPinName());
            ImGui::SameLine();
            (*it).pin_initial->draw(fw);
        }
    }

    void draw_input_redirect(NodeView * fw,float sz_y,bool draw) {
        if (m_external_in_order.empty()) return;

        auto py = ImGui::GetCursorPosY();
        double inc = sz_y / (double) (m_external_in_order.size());
        for (auto it = m_external_in_order.cbegin();it!=m_external_in_order.cend();it++) {
            // ImGui::SetCursorPosY(py);
            (*it).pin_group->draw(fw);
            ImGui::SameLine();
            ImGui::Text("%s",(*it).pin_initial->getPinName());
            py+=inc;

            if (draw) {
                draw_link_redirect((*it).pin_group->getId(),
                                   (it)->pin_initial->getId(),
                                   ImColor(255,0,0,255));
            }
        }
    }


    void draw_output_redirect(NodeView * fw, float sz_x,float sz_y,bool draw) {
        if (m_external_out_order.empty()) return;

        auto py = ImGui::GetCursorPosY();
        double inc = sz_y / (double) (m_external_out_order.size());

        float px = ImGui::GetCursorPosX();
        for (auto it = m_external_out_order.cbegin();it!=m_external_out_order.cend();it++) {
            // ImGui::SetCursorPosY(py);
            float sz = ImGui::CalcTextSize((*it).pin_initial->getPinName()).x;
            ImGui::SetCursorPosX(px + sz_x - sz - 40);
            ImGui::Text("%s",(*it).pin_initial->getPinName());
            ImGui::SameLine();
            (*it).pin_group->draw(fw);
            py+=inc;

            if (draw) {
                draw_link_redirect((it)->pin_initial->getId(),
                                   (*it).pin_group->getId(),
                                   ImColor(255,0,0,255));
            }
        }
    }




private:
    std::map<BaseSocket *, std::shared_ptr<GroupSocketIn> > m_external_pins_in;
    std::map<BaseSocket *, std::shared_ptr<GroupSocketOut> > m_external_pins_out;
    std::map<LinkGui *,std::shared_ptr<LinkGui>> m_redirect_links;
    std::vector<BaseSocket *> m_internal_sockets;

    std::vector<OrderedGroupPin> m_external_in_order;
    std::vector<OrderedGroupPin> m_external_out_order;

    float do_draw(NodeView * ,unsigned ) const override {
        // m_socket->draw(fw);
        return PIN_ICON_SIZE;
    }

};


// class GroupNodePinGui : public NodePinGui {
// public:

//     const std::type_info& getTypeInfo() const override {
//         return typeid(*this);
//     }

//     void get_links(std::vector<LinkGui*> & links) override {
//         // m_socket->get_links(links);
//     }

//     void gather_sockets(std::vector<BaseSocket*> & sockets) {
//         for (auto it = m_external_pins_in.cbegin();it!=m_external_pins_in.cend();) {
//             sockets.push_back(it->second.get());
//         }
//         for (auto it = m_external_pins_out.cbegin();it!=m_external_pins_out.cend();) {
//             sockets.push_back(it->second.get());
//         }
//     }

//     void sync_external_pins(const std::vector<LinkGui*> & links) {
//         std::set<BaseSocket*> external_sockets_in;
//         std::set<BaseSocket*> external_sockets_out;

//         for (unsigned i=0;i<links.size();i++) {
//             auto * link = links[i];

//             auto it_in = is_internal_socket(link->getInputSocket());
//             auto it_out = is_internal_socket(link->getOutputSocket());
//             const bool is_external_in = it_in == -1;
//             const bool is_external_out = it_out == -1;

//             if (! is_external_in && is_external_out) {
//                 if (link->getOutputSocket()->type()) external_sockets_out.insert(link->getOutputSocket());
//                 else external_sockets_in.insert(link->getOutputSocket());
//             } else if (is_external_in && ! is_external_out) {
//                 if (link->getInputSocket()->type()) external_sockets_out.insert(link->getInputSocket());
//                 else external_sockets_in.insert(link->getInputSocket());
//             }
//         }

//         for (auto it = m_external_pins_in.begin();it!=m_external_pins_in.end();) {
//             if (external_sockets_in.find(it->first) == external_sockets_in.cend()) it = m_external_pins_in.erase(it);
//             else it++;
//         }

//         for (auto it = m_external_pins_out.begin();it!=m_external_pins_out.end();) {
//             if (external_sockets_out.find(it->first) == external_sockets_out.cend()) it = m_external_pins_out.erase(it);
//             else it++;
//         }

//         for (auto it = external_sockets_in.begin();it!=external_sockets_in.end();it++) {
//             if (m_external_pins_in.find(*it) == m_external_pins_in.cend()) {
//                 std::shared_ptr<GroupSocketIn> pin(new GroupSocketIn(*it,this));
//                 m_external_pins_in[*it] = pin;
//             }
//         }

//         for (auto it = external_sockets_out.begin();it!=external_sockets_out.end();it++) {
//             if (m_external_pins_out.find(*it) == m_external_pins_out.cend()) {
//                 std::shared_ptr<GroupSocketOut> pin(new GroupSocketOut(*it,this));
//                 m_external_pins_out[*it] = pin;
//             }
//         }
//     }

//     float draw_pins(NodeView * fw, float sz) {
//         float px = ImGui::GetCursorPosX();
//         float py = ImGui::GetCursorPosY();
//         for (auto it = m_external_pins_in.cbegin();it!=m_external_pins_in.cend();it++) {
//             it->first->draw(fw);
//         }

//         ImGui::SetCursorPosY(py);
//         ImGui::Dummy(ImVec2(0,0));
//         for (auto it = m_external_pins_out.cbegin();it!=m_external_pins_out.cend();it++) {
//             ImGui::SetCursorPosX(px + sz - 40);
//             it->first->draw(fw);
//         }

//         return 0.0;
//     }


//     float draw_redirect(NodeView * fw, float sz) {
//         float px = ImGui::GetCursorPosX();
//         float py = ImGui::GetCursorPosY();
//         for (auto it = m_external_pins_out.cbegin();it!=m_external_pins_out.cend();it++) {
//             it->second->draw(fw);

//             // // if (ed::GetHoveredPin() == it->first->getId() || ed::GetHoveredPin() == it->second->getId()) {
//             //     auto pin1 = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindPin(it->first->getId());
//             //     auto pin2 = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindPin(it->second->getId());
//             //     if (pin1 == NULL || pin2==NULL) continue;

//             //     ImRect bounds1 = pin1->GetBounds(); // ou pin->m_Bounds
//             //     ImRect bounds2 = pin2->GetBounds(); // ou pin->m_Bounds
//             //     ImVec2 p0((bounds1.Min.x + bounds1.Max.x) * 0.5f,(bounds1.Min.y + bounds1.Max.y) * 0.5f);
//             //     ImVec2 p1((bounds2.Min.x + bounds2.Max.x) * 0.5f,(bounds2.Min.y + bounds2.Max.y) * 0.5f);

//             //     // Contrôle pour une courbe Bezier
//             //     float dx = (p1.x - p0.x) * 0.3f; // distance horizontale pour les tangentes
//             //     if (dx<0) dx*=-1;
//             //     ImVec2 p0_ctrl = ImVec2(p0.x + dx, p0.y);
//             //     ImVec2 p1_ctrl = ImVec2(p1.x - dx, p1.y);

//             //     ImDrawList* drawList = ImGui::GetWindowDrawList();
//             //     drawList->AddBezierCubic(
//             //         p0, p0_ctrl, p1_ctrl, p1,
//             //         ImColor(255,255,255,50),
//             //         1.0f,
//             //         32 // segments
//             //     );
//             // // }
//         }

//         ImGui::SetCursorPosY(py);
//         ImGui::Dummy(ImVec2(0,0));
//         for (auto it = m_external_pins_in.cbegin();it!=m_external_pins_in.cend();it++) {
//             ImGui::SetCursorPosX(px + sz - 40);
//             it->second->draw(fw);

//             // // if (ed::GetHoveredPin() == it->first->getId() || ed::GetHoveredPin() == it->second->getId()) {
//             //     auto pin1 = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindPin(it->first->getId());
//             //     auto pin2 = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->FindPin(it->second->getId());
//             //     if (pin1 == NULL || pin2==NULL) continue;

//             //     ImRect bounds1 = pin1->GetBounds(); // ou pin->m_Bounds
//             //     ImRect bounds2 = pin2->GetBounds(); // ou pin->m_Bounds
//             //     ImVec2 p0((bounds1.Min.x + bounds1.Max.x) * 0.5f,(bounds1.Min.y + bounds1.Max.y) * 0.5f);
//             //     ImVec2 p1((bounds2.Min.x + bounds2.Max.x) * 0.5f,(bounds2.Min.y + bounds2.Max.y) * 0.5f);

//             //     // Contrôle pour une courbe Bezier
//             //     float dx = (p1.x - p0.x) * 0.3f; // distance horizontale pour les tangentes
//             //     if (dx>0) dx*=-1;
//             //     ImVec2 p0_ctrl = ImVec2(p0.x + dx, p0.y);
//             //     ImVec2 p1_ctrl = ImVec2(p1.x - dx, p1.y);

//             //     ImDrawList* drawList = ImGui::GetWindowDrawList();
//             //     drawList->AddBezierCubic(
//             //         p0, p0_ctrl, p1_ctrl, p1,
//             //         ImColor(255,255,255,50),
//             //         1.0f,
//             //         32 // segments
//             //     );
//             // // }
//         }



//         return 0.0;
//     }

//     bool is_alive_link(LinkGui* link, const std::vector<LinkGui*>& links) {
//         return std::find(links.begin(), links.end(), link) != links.end();
//     }

//     int is_internal_socket(BaseSocket* s) {
//         for (unsigned i=0;i<m_internal_sockets.size();i++) {
//             if (m_internal_sockets[i] == s) return i;
//         }
//         return -1;
//     }

//     void redirect_links(std::vector<LinkGui*> & links) {

//         for (auto it = m_redirect_links.begin(); it != m_redirect_links.end(); ) {
//             if (! is_alive_link(it->first,links)) it = m_redirect_links.erase(it);
//             else ++it;
//         }

//         for (unsigned i=0;i<links.size();i++) {
//             auto * link = links[i];

//             auto it_in = is_internal_socket(link->getInputSocket());
//             auto it_out = is_internal_socket(link->getOutputSocket());
//             const bool is_external_in = it_in == -1;
//             const bool is_external_out = it_out == -1;

//             if (! is_external_in && is_external_out) {
//                 auto it = m_redirect_links.find(link);

//                 if (it == m_redirect_links.end()) {
//                     BaseSocket * in = link->getOutputSocket();
//                     BaseSocket * out = m_external_pins_out[link->getOutputSocket()].get();

//                     std::shared_ptr<LinkGui> l(new LinkGui(in,out));
//                     m_redirect_links[link] = l;
//                     links[i] = l.get();
//                 } else {
//                     links[i] = it->second.get();
//                 }
//             } else if (is_external_in && ! is_external_out) {
//                 auto it = m_redirect_links.find(link);

//                 if (it == m_redirect_links.end()) {
//                     BaseSocket * in = m_external_pins_in[link->getInputSocket()].get();
//                     BaseSocket * out = link->getInputSocket();

//                     std::shared_ptr<LinkGui> l(new LinkGui(in,out));
//                     m_redirect_links[link] = l;
//                     links[i] = l.get();
//                 } else {
//                     links[i] = it->second.get();
//                 }
//             }
//         }
//     }

//     std::vector<BaseSocket *> & getInternalSockets() { return m_internal_sockets; }


//     float draw_input(NodeView * fw, float sz) {
//         return 0.0;
//     }

//     float draw_output(NodeView * fw, float sz) {
//         return 0.0;
//     }

// private:
//     std::map<BaseSocket *, std::shared_ptr<GroupSocketIn> > m_external_pins_in;
//     std::map<BaseSocket *, std::shared_ptr<GroupSocketOut> > m_external_pins_out;
//     std::map<LinkGui *,std::shared_ptr<LinkGui>> m_redirect_links;
//     std::vector<BaseSocket *> m_internal_sockets;
//     std::vector<std::shared_ptr<LinkGui>> m_pin_links;

//     float do_draw(NodeView * fw,unsigned ) const override {
//         // m_socket->draw(fw);
//         return PIN_ICON_SIZE;
//     }

// };

}

