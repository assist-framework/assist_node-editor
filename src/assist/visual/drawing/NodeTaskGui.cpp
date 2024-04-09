#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/NodeView.h>

namespace assist::visual {

class DataLinkInOutPin : public NodePinGui {
public:

    DataLinkInOutPin(core::BaseDataLinkInOut::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()) {}

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        PinIn::SPtr pin_in = owner->internalData().get_or_create<PinIn>(this,m_owner_node);
        PinDataOut::SPtr pin_out = owner->internalData().get_or_create<PinOut,PinDataOut>(this,m_owner_node);

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

//        int alpha = INVALID_ALPHA;
//        if (owner->isConnected() && owner->getLinked()->isValid()) alpha = VALID_ALPHA;
        bool isConnected = owner->isConnected();

        float posX = ImGui::GetCursorPosX();
        if (!isConnected) pin_in->draw(fw,false,INVALID_ALPHA);
        else if (owner->isLocalValid()) pin_in->draw(fw,true,VALID_ALPHA);
        else pin_in->draw(fw,owner->isConnected(),INVALID_ALPHA);

        ImGui::SameLine(0);


        ImGui::SetCursorPosX(posX + (size - calc) * 0.5);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        ImGui::Text("%s",owner->getName().c_str());
        ImGui::SameLine(0);

        ImGui::SetCursorPosY(initY);
        ImGui::SetCursorPosX(posX + size - 25);

        if (owner->isLocalValid()) pin_out->draw(fw,true,INVALID_ALPHA);
        else pin_out->draw(fw,true,VALID_ALPHA);

        return calc;
    }

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable::WPtr getBaseConnectable(bool /*type*/) override {
        return m_owner;
    }

    bool canConnect(bool type, Connectable * c) override {
        if (type) {
            auto owner = m_owner.lock();
            if(!owner) return false;
            return owner->canConnect(c->getTypeInfo());
        } else {

            return false;
        }
    }

    void connect(bool type, Connectable * c) override {
        if (type) {
            auto owner = m_owner.lock();
            if(!owner) return ;

            auto d = c->getBaseConnectable(!type).lock();
            if(d) owner->connect(d.get());
        } else {
//            if (c->canHandleConnection())
//                c->connect(!type, this);
        }
    }

    void disconnect(bool type, Connectable * c) {
        if (type) {
            auto owner = m_owner.lock();
            if(!owner) return ;
            auto d = c->getBaseConnectable(!type).lock();

            if (d) owner->disconnect(d.get());
        } else {
//            if (c->canHandleConnection())
//                c->disconnect(!type, this);
        }
    }

    void draw_links(NodeView * n) override {
        auto owner = m_owner.lock();
        if(!owner) return ;

        m_internal_link.set_links(owner.get(),owner->getLinked());
        m_internal_link.draw_link(n);
    }

    void getLinks(std::vector<LinkGui*> & links) override {
        links.push_back(&m_internal_link);
    }

private:
    LinkGui m_internal_link;
    core::BaseDataLinkInOut::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
};

class DataLinkInPin : public NodePinGui {
public:

    DataLinkInPin(core::BaseDataLinkIn::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()) {}

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable::WPtr getBaseConnectable(bool type) override {
        if (type) return m_owner;
        else return core::BaseConnectable::WPtr();
    }

    float draw(NodeView * fw,unsigned ) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

        PinIn::SPtr pin_in = owner->internalData().get_or_create<PinIn>(this,m_owner_node);

        bool connected = owner->isConnected();
        int alpha = INVALID_ALPHA;
        if (connected && owner->getLinked()->isValid()) alpha = VALID_ALPHA;
        pin_in->draw(fw,owner->isConnected(),alpha);

        ImGui::SameLine(0);
        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);


        ImGui::Text("%s",owner->getName().c_str());

        return calc;
    }

    void draw_links(NodeView * n) override {
        auto owner = m_owner.lock();
        if(!owner) return;
//        if (m_link->getLinked() == NULL) return;

//        GuiPinData * pin_in = m_link->internalData().get<PinIn>();

//        if (pin_in == NULL) return;

//        PinOut * pin_out = m_link->getLinked()->internalData().get<PinOut>();

//        if (pin_out == NULL) return;


//        ImColor color_link(255,255,255);
//        ImColor color_link_noCallBack(100,100,100);
////		if(m_link->hasOption(core::LinkOption::NO_CALLBACK))

//		core::TaskNode* taskOwner = dynamic_cast<core::TaskNode*>(m_link->getOwner());
//		if((taskOwner && (taskOwner->getExecuteMap().find(m_link)!=taskOwner->getExecuteMap().cend())) || !taskOwner)
//		{
//			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);
//		}
//		else
//			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link_noCallBack, 2.0f);
////		else
////			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);

        m_internal_link.set_links(owner.get(),owner->getLinked());
        m_internal_link.draw_link(n);
    }

    void getLinks(std::vector<LinkGui*> & links) override {
        links.push_back(&m_internal_link);
    }

    bool canConnect(bool type,Connectable * c) override {
        if (! type) return false;
        auto d = c->getBaseConnectable(false).lock();
        if (! d) return false;
        auto owner = m_owner.lock();
        if(!owner) return false;
        return owner->canConnect(c->getTypeInfo());
    }

    void connect(bool type,Connectable * c) override {
        if (! type) return;

        auto owner = m_owner.lock();
        if(!owner) return ;

        auto d = c->getBaseConnectable(false).lock();
        if (d) owner->connect(d.get());
    }

    void disconnect(bool type,Connectable * c) {
        if (! type) return;

        auto owner = m_owner.lock();
        if(!owner) return ;

        auto d = c->getBaseConnectable(false).lock();
        if (d) owner->disconnect(d.get());
    }

private:
    LinkGui m_internal_link;
    core::BaseDataLinkIn::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
};

class DataLinkOutPin : public NodePinGui {
public:

    DataLinkOutPin(core::BaseDataLinkOut::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()) {}

    virtual ~DataLinkOutPin () {}

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable::WPtr getBaseConnectable(bool type) override {
        if (type) return core::BaseDataContainer::WPtr();
        else return m_owner;
    }

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - PIN_RIGHT_SHIFT);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        PinOut::SPtr pin_out = owner->internalData().get_or_create<PinOut>(this,m_owner_node);

        ImGui::Text("%s",owner->getName().c_str());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        bool connected = owner->isConnected();
        int alpha = INVALID_ALPHA;
        if (connected && owner->getLinked()->isValid()) alpha = VALID_ALPHA;

        pin_out->draw(fw,connected,alpha);

        return calc;
    }

    bool canConnect(bool type, Connectable * c) override {
        if (type) return false;
        auto d = c->getBaseConnectable(true).lock();
        if (! d) return false;
        auto owner = m_owner.lock();
        if(!owner) return false;
        return owner->canConnect(c->getTypeInfo());
    }

    void connect(bool type, Connectable * c) override {
        if (type) return;

        auto owner = m_owner.lock();
        if(!owner) return ;

        auto d = c->getBaseConnectable(true).lock();
        if (d) owner->connect(d.get());
    }

    void disconnect(bool type, Connectable * c) override {
        if (type) return;

        auto owner = m_owner.lock();
        if(!owner) return ;

        auto d = c->getBaseConnectable(true).lock();
        if (d) owner->disconnect(d.get());
    }

    void draw_links(NodeView * n) override {
        auto owner = m_owner.lock();
        if(!owner) return;

        m_internal_link.set_links(owner->getLinked(),owner.get());
        m_internal_link.draw_link(n);
    }

    void getLinks(std::vector<LinkGui*> & links) override {
        links.push_back(&m_internal_link);
    }

private:
    core::BaseDataLinkOut::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
    LinkGui m_internal_link;
};

class SignalOutPin : public NodePinGui {
public:
    SignalOutPin(core::BaseSignalOut::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()){}

    virtual ~SignalOutPin () {}

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - PIN_RIGHT_SHIFT);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        PinSignalOut::SPtr pin_out = owner->internalData().get_or_create<PinOut,PinSignalOut>(this,m_owner_node);

        ImGui::Text("%s",owner->getName().c_str());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        pin_out->draw(fw,true,VALID_ALPHA);

        return calc;
    }

    const std::type_info & getTypeInfo() const override { return m_type_info; }

    core::BaseConnectable::WPtr getBaseConnectable(bool type) override {
        if (type) return core::BaseConnectable::WPtr();
        else return m_owner;
    }

    bool canConnect(bool , Connectable * ) override { return false; }

    void connect(bool , Connectable * ) override {}

    void disconnect(bool , Connectable * ) override {}

    //Only pins are resposible for draw connection no data
    void draw_links(NodeView * ) override {}

    void getLinks(std::vector<LinkGui*> & ) override {}

private:
    core::BaseSignalOut::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
};

class SignalInputPin : public NodePinGui {
public:

    SignalInputPin(core::SignalIn::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()){}

    float draw(NodeView * fw,unsigned ) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

        PinSig::SPtr pin_in = owner->internalData().get_or_create<PinIn,PinSig>(this,m_owner_node);

        pin_in->draw(fw,owner->getLinked().size());
        ImGui::SameLine(0);


        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        ImGui::Text("%s",owner->getName().c_str());
//		ImGui::SetCursorPosY(initY);

        return calc;
    }

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseConnectable::WPtr getBaseConnectable(bool type) override {
        if (type) return m_owner;
        return core::BaseDataContainer::WPtr();
    }

    bool canConnect(bool type, Connectable * c) override {
        if (!type) return false;
//        auto d = c->getData().lock();
//        if (! d) return false;
        auto owner = m_owner.lock();
        if(!owner) return false;
        return owner->canConnect(c->getTypeInfo());
    }

    void connect(bool type, Connectable * c) override {
        if (!type) return;

        auto owner = m_owner.lock();
        if(!owner) return ;

        auto d = c->getBaseConnectable(false).lock();
        if (d) owner->connect(d.get());
    }

    void disconnect(bool type, Connectable * c) override {
        if (!type) return;

        auto owner = m_owner.lock();
        if(!owner) return ;

        auto d = c->getBaseConnectable(false).lock();
        if (d) owner->disconnect(d.get());
        else owner->disconnect(NULL);
    }

    void draw_links(NodeView * n) override {
        auto owner = m_owner.lock();
        if(!owner) return;

        std::set<core::BaseConnectable*> toerase;
        for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
            if (!owner->isConnected(it->first))
                toerase.insert(it->first);
        }

        for (auto it=toerase.cbegin();it!=toerase.cend();it++) {
            m_internal_link.erase(*it);
        }

        for (auto it=owner->getLinked().cbegin();it!=owner->getLinked().cend();it++) {
            auto link = m_internal_link.find(*it);
            if (link == m_internal_link.cend()) {
                std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui());
                sptr->set_links(owner.get(),*it);
                sptr->draw_link(n);
                m_internal_link[*it] = sptr;
            } else {
                link->second->set_links(owner.get(),*it);
                link->second->draw_link(n);
            }
        }
    }

    void getLinks(std::vector<LinkGui*> & links) override {
        for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
            links.push_back(it->second.get());
        }
    }

private:
    SignalIn::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
    std::map<core::BaseConnectable*,std::shared_ptr<LinkGui> > m_internal_link;
};

class DataListInputPin : public NodePinGui {
public:

   DataListInputPin(core::BaseDataListInput::SPtr l,BaseNodeGui * o)
   : m_owner(l)
   , m_owner_node(o)
   , m_type_info(l->getTypeInfo()){}

   float draw(NodeView * fw,unsigned ) override {
       auto owner = m_owner.lock();
       if(!owner) return 0.0;

       float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

       PinList::SPtr pin_in = owner->internalData().get_or_create<PinIn,PinList>(this,m_owner_node);

       pin_in->draw(fw,owner->getLinked().size());
       ImGui::SameLine(0);


       const int s_PinIconSize = 24;
       float initY = ImGui::GetCursorPosY() ;
       ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

       ImGui::Text("%s",owner->getName().c_str());
//		ImGui::SetCursorPosY(initY);

       return calc;
   }

   const std::type_info & getTypeInfo() const override {
       return m_type_info;
   }

   core::BaseConnectable::WPtr getBaseConnectable(bool type) override {
       if (type) return m_owner;
       else return core::BaseDataContainer::WPtr();
   }

   bool canConnect(bool type, Connectable * c) override {
       if (!type) return false;
//       auto d = c->getBaseConnectable().lock();
//       if (! d) return false;
       auto owner = m_owner.lock();
       if(!owner) return false;

       return owner->canConnect(c->getTypeInfo());
   }

   void connect(bool type, Connectable * c) override {
       if (!type) return;

       auto owner = m_owner.lock();
       if(!owner) return ;

       auto d = c->getBaseConnectable(false).lock();
       if (d) owner->connect(d.get());
   }

   void disconnect(bool type, Connectable * c) override {
       if (!type) return;

       auto owner = m_owner.lock();
       if(!owner) return ;

       auto d = c->getBaseConnectable(false).lock();
       if (d) owner->disconnect(d.get());
       owner->disconnect(NULL);
   }

   void draw_links(NodeView * n) override {
       auto owner = m_owner.lock();
       if(!owner) return;

       std::set<core::BaseDataContainer*> toerase;
       for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
           if (!owner->isConnected(it->first))
               toerase.insert(it->first);
       }

       for (auto it=toerase.cbegin();it!=toerase.cend();it++) {
           m_internal_link.erase(*it);
       }

       for (auto it=owner->getLinked().cbegin();it!=owner->getLinked().cend();it++) {
           auto link = m_internal_link.find(*it);
           if (link == m_internal_link.cend()) {
               std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui());
               sptr->set_links(owner.get(),*it);
               sptr->draw_link(n);
               m_internal_link[*it] = sptr;
           } else {
               link->second->set_links(owner.get(),*it);
               link->second->draw_link(n);
           }
       }
   }

   void getLinks(std::vector<LinkGui*> & links) override {
       for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
           links.push_back(it->second.get());
       }
   }

private:
   core::BaseDataListInput::WPtr m_owner;
   BaseNodeGui * m_owner_node;
   const std::type_info & m_type_info;
   std::map<core::BaseDataContainer*,std::shared_ptr<LinkGui> > m_internal_link;
};

Vec4f NodeTaskGui::getColor(NodeView * fw) {
    if (m_setColor) return m_color;
    else return fw->p_task_color.getValue();
}

void NodeTaskGui::drawHeader(NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;

//    auto size = ed::GetNodeSize(getId());

    ContextParam & node_param = m_params[fw->getContextId()];
    std::string taskType = //std::string("TaskNode<") +
                           node->getClassName()
                           //+ std::string(">")
                           ;

    double name_size = ImGui::CalcTextSize(node->getName().c_str()).x;
    double class_template_size = ImGui::CalcTextSize(taskType.c_str()).x;


    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0] + node_param.size[0] * 0.5 - name_size * 0.5,
                               node_param.cursor_position[1]));

    ImGui::TextUnformatted(node->getName().c_str());

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0] + node_param.size[0] * 0.5 - class_template_size * 0.5,
                               node_param.cursor_position[1] + 15));
    ImGui::TextUnformatted(taskType.c_str());

    ImGui::Spacing();
    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    node_param.header_size = Vec2d(std::max(name_size,class_template_size),
                                   ImGui::GetCursorPos().y - node_param.cursor_position[1]);
}

void NodeTaskGui::drawPins(NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;

//    ImGui::Spacing();
    ContextParam & node_param = m_params[fw->getContextId()];
    ImVec2 size(node_param.size[0],node_param.size[1]);

    ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],
                               node_param.cursor_position[1] + node_param.header_size[1]));

    float sz_in = 0;
    float sz_out = 0;
    float sz_inout = 0;

    double pos_y = ImGui::GetCursorPosY();
    if (fw->show_signals()) {
        bool has_signal = false;

        for (auto it = node->getInputSignals().cbegin(); it != node->getInputSignals().cend(); it++) {
            core::SignalIn::SPtr link = *it;
            if (! link->isExported()) continue;
            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, SignalInputPin>(link,this);
            float calc = data_link->draw(fw, size.x);
            sz_in = std::max(sz_in, calc);
            has_signal = true;
        }

        double pos_y_signal = ImGui::GetCursorPosY();
        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y));

        for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
            core::BaseSignalOut::SPtr link = *it;
            if (! link->isExported()) continue;
            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link,this);
            float calc = data_link->draw(fw,size.x);
            sz_out = std::max(sz_out,calc);
            has_signal = true;
        }

        double y_signal_out = ImGui::GetCursorPosY();
        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],std::max(pos_y_signal,y_signal_out)));
        if (has_signal) {
            ImGui::GetWindowDrawList()->AddRectFilled(
                    ImGui::GetCursorScreenPos(),
                    ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
                    ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

            ImGui::Spacing();
        }
    }

    if (fw->show_data_links()) {
        for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
            core::BaseDataLinkInOut::SPtr link = *it;
            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link,this);
            float calc = data_link->draw(fw,size.x);
            sz_inout = std::max(sz_inout,calc);
        }

        double pos_y_inout = ImGui::GetCursorPosY();

        for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
            core::BaseParameter::SPtr link = *it;

            if (link->hasFlag(core::BaseParameter::EXPORT_IN)) {
                ParamInPin::SPtr data_link = link->internalData().get_or_create<ParamInPin, ParamInPin>(link,this);
                float calc = data_link->draw(fw, size.x);
                sz_in = std::max(sz_in, calc);
            }
        }
        for (auto it = node->getDataListInput().cbegin(); it != node->getDataListInput().cend(); it++) {
            core::BaseDataListInput::SPtr link = *it;
            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui, DataListInputPin>(link,this);
            float calc = data_link->draw(fw, size.x);
            sz_in = std::max(sz_in, calc);
        }
        for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
            core::BaseDataLinkIn::SPtr link = *it;
            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link,this);
            float calc = data_link->draw(fw,size.x);
            sz_in = std::max(sz_in,calc);
        }

        double height_in = ImGui::GetCursorPosY();
        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],pos_y_inout));

        for (auto it = node->getParams().cbegin(); it != node->getParams().cend(); it++) {
            core::BaseParameter::SPtr link = *it;

            if (link->hasFlag(core::BaseParameter::EXPORT_OUT)) {
                ParamOutPin::SPtr data_link = link->internalData().get_or_create<ParamOutPin, ParamOutPin>(link,this);
                float calc = data_link->draw(fw, size.x);
                sz_out = std::max(sz_out, calc);
            }
        }

        for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
            core::BaseDataLinkOut::SPtr link = *it;
            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link,this);
            float calc = data_link->draw(fw,size.x);
            sz_out = std::max(sz_out,calc);
        }

        double height_out = ImGui::GetCursorPosY();
        ImGui::SetCursorPos(ImVec2(node_param.cursor_position[0],std::max(height_in,height_out)));
    }

    if (fw->show_tasks()) {
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(node_param.size[0], 0),
        ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        m_task_hovered = NULL;
        for(unsigned t=0;t<node->getTasks().size();t++) {
            core::LocalTask* task = node->getTasks()[t].get();
            double name_size = ImGui::CalcTextSize(task->getName().c_str()).x;

            bool selected = false;
            ImGui::SetCursorPosX(node_param.cursor_position[0]);
            ImGui::Selectable("",&selected, 0, ImVec2(name_size,0));
            ImGui::SameLine();
            if (ImGui::IsItemHovered()) m_task_hovered = task;
            ImGui::SetCursorPosX(node_param.cursor_position[0]);
            if (task->isValid())
                ImGui::TextColored(ImVec4(0,250,0,255), "%s", task->getName().c_str());
            else
                ImGui::TextColored(ImVec4(250,0,0,255), "%s", task->getName().c_str());
        }
    }

    double sizeX = std::max(sz_in + sz_out + 100, sz_inout + 70);
    node_param.pin_size = Vec2d(sizeX,ImGui::GetCursorPosY() - pos_y);
}

void NodeTaskGui::draw_links(const std::string & , NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;

    if (fw->show_data_links()) {
        for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
            core::BaseDataLinkInOut::SPtr link = *it;
            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInOutPin>(link,this);
            data_link->draw_links(fw);
        }

        for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
            core::BaseDataLinkIn::SPtr link = *it;
            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkInPin>(link,this);
            data_link->draw_links(fw);
        }

        for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
           core::BaseDataLinkOut::SPtr link = *it;
            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataLinkOutPin>(link,this);
            data_link->draw_links(fw);
        }

        for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
            core::BaseDataListInput::SPtr link = *it;
            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,DataListInputPin>(link,this);
            data_link->draw_links(fw);
        }
    }

    if (fw->show_signals()) {
        for (auto it=node->getInputSignals().cbegin();it!=node->getInputSignals().cend();it++) {
            SignalIn::SPtr link = *it;
            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalInputPin>(link,this);
            data_link->draw_links(fw);
        }

        for (auto it=node->getOutputSignals().cbegin();it!=node->getOutputSignals().cend();it++) {
            core::BaseSignalOut::SPtr link = *it;
            if (! link->isExported()) continue;
            NodePinGui::SPtr data_link = link->internalData().get_or_create<NodePinGui,SignalOutPin>(link,this);
            data_link->draw_links(fw);
        }
    }
}

void NodeTaskGui::draw_resize(const std::string & cid, NodeView * fw) {
    ed::NodeId resize_id(&m_resize);
    if (ed::IsNodeSelected(resize_id)) {
        ed::SelectNode(getId(),true);
        ed::DeselectNode(resize_id);
    }

    const float RESIZE_PADDING = fw->p_resizePadding.getValue();

    ed::SetNodePosition(resize_id, ed::GetNodePosition(getId())+ ImVec2(-RESIZE_PADDING,-RESIZE_PADDING)*0.5);

    ed::PushStyleColor(ed::StyleColor_GroupBorder, ImColor(0, 0, 0, 0));
    ed::PushStyleColor(ed::StyleColor_GroupBg, ImColor(0, 0, 0,0));
    ed::PushStyleVar(ed::StyleVar_NodeBorderWidth, 0);
//    ed::PushStyleColor(ed::StyleColor_NodeBg, ImColor(0, 0, 0,0));
//    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0);
    ed::BeginNode(resize_id);

    auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNodeBuilder();
    builder.m_IsGroup = true;

    Vec2d size = getSize(cid);

    double w = std::max((float) size[0]+RESIZE_PADDING,m_minimum_size.x);
    double h = std::max((float) size[1]+RESIZE_PADDING,m_minimum_size.y);

    ImVec2 size_resize(w ,h );

    ImVec2 posHeader = ImGui::GetCursorScreenPos();
    ImGui::Dummy(size_resize);
    builder.m_GroupBounds = ImRect(posHeader, posHeader + size_resize);
    builder.m_GroupBounds.Floor();

    ed::EndNode();
//	ImGui::PopStyleVar();
    ed::PopStyleColor();
    ed::PopStyleColor();
    ed::PopStyleVar();

//    m_size = m_node->d_size.getValue();
}

void NodeTaskGui::draw(const std::string & cid,NodeView * fw) {
    ContextParam & node_param = m_params[cid];

//    auto alpha = fw->p_alpha.getValue();
    Vec4f c = getColor(fw);

    if (m_grouping) ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(0,255,0,255));
    else ed::PushStyleColor(ed::StyleColor_NodeBg, ImVec4(c[0],c[1],c[2],c[3]));

    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, c[3]);


    ed::BeginNode(m_ID);

    ed::SetNodePosition(getId(), ImVec2(node_param.position[0],node_param.position[1]));
    ImVec2 posc = ImGui::GetCursorPos();
    node_param.cursor_position = Vec2d(posc.x,posc.y);
    ImGui::Dummy(ImVec2(node_param.size[0],node_param.size[1]));

    drawHeader(fw);
    drawPins(fw);

//    double header_height = ImGui::GetCursorPos().y - posc.y;
//    ImVec2 posHeader = ImVec2(node_param.position[0],node_param.position[1]);//ImGui::GetCursorPos();

    ImVec2 minimumSize = ImVec2(std::max(node_param.header_size[0],node_param.pin_size[0]),
                                node_param.header_size[1]+node_param.pin_size[1]);
    if (node_param.size[0]<minimumSize[0]) node_param.size[0] = minimumSize[0];
    if (node_param.size[1]<minimumSize[1]) node_param.size[1] = minimumSize[1];

    m_minimum_size = minimumSize;

    double widget_width = node_param.size[0] - 20;
    double widget_height = node_param.size[1] - minimumSize.y - 12;
    ImGui::Dummy(ImVec2(widget_width,widget_height));

    ed::EndNode();

    ImGui::PopStyleVar();
    ed::PopStyleColor();

////    m_resize.resize(d_size.getValue());
//    if (getResize()!=NULL)
//        getResize()->draw(cid,fw);
    draw_resize(cid,fw);
}

void NodeTaskGui::renderWidget(const std::string & , int ,NodeView * ) {}


void NodeTaskGui::dragAction(const std::string & cid,NodeView * fw) {
    auto pos = ed::GetNodePosition(getId());
    setPosition(cid,pos.x,pos.y);

    ImGuiIO& io = ImGui::GetIO();
    if (io.MouseReleased[ImGuiMouseButton_Left]) {
        fw->do_group_or_ungroup(this);
        m_grouping = false;
    } else m_grouping = fw->try_group_or_ungroup(this);
}

}
