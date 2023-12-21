#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/NodeView.h>

namespace assist::visual {

class DataLinkInOutPin : public TaskPinGui {
public:

    DataLinkInOutPin(core::BaseDataLinkInOut::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()) {}

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        PinIn::SPtr pin_in = owner->internalData().get_or_create<PinIn>(this,m_owner_node).lock();
        PinDataOut::SPtr pin_out = owner->internalData().get_or_create<PinOut,PinDataOut>(this,m_owner_node).lock();

//        std::cout << "LINK " << m_linkID.AsPointer<void*>() << " : " << pin_in->getId().AsPointer<void*>() << " | " << pin_out->getId().AsPointer<void*>() << std::endl;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

        bool connected = owner->isConnected();
        int alpha = INVALID_ALPHA;
        if (owner->isConnected() && owner->getLinked()->isValid()) alpha = VALID_ALPHA;

        float posX = ImGui::GetCursorPosX();
        pin_in->draw(fw,connected,alpha);
        ImGui::SameLine(0);


        ImGui::SetCursorPosX(posX + (size - calc) * 0.5 - 10);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        ImGui::Text("%s",owner->getName().c_str());
        ImGui::SameLine(0);

        ImGui::SetCursorPosY(initY);
        ImGui::SetCursorPosX(posX + size - 42);
        pin_out->draw(fw,owner->isConnected(),alpha);

        return calc;
    }

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseDataContainer::WPtr getDataContainer() override {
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

            auto d = c->getDataContainer().lock();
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
            auto d = c->getDataContainer().lock();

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

class DataLinkInPin : public TaskPinGui {
public:

    DataLinkInPin(core::BaseDataLinkIn::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()) {}

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseDataContainer::WPtr getDataContainer() override {
        return core::BaseDataContainer::WPtr();
    }

    float draw(NodeView * fw,unsigned ) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

        PinIn::SPtr pin_in = owner->internalData().get_or_create<PinIn>(this,m_owner_node).lock();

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
        auto d = c->getDataContainer().lock();
        if (! d) return false;
        auto owner = m_owner.lock();
        if(!owner) return false;
        return owner->canConnect(c->getTypeInfo());
    }

    void connect(bool type,Connectable * c) override {
        if (! type) return;

        auto owner = m_owner.lock();
        if(!owner) return ;

        auto d = c->getDataContainer().lock();
        if (d) owner->connect(d.get());
    }

    void disconnect(bool type,Connectable * c) {
        if (! type) return;

        auto owner = m_owner.lock();
        if(!owner) return ;

        auto d = c->getDataContainer().lock();
        if (d) owner->disconnect(d.get());
    }

private:
    LinkGui m_internal_link;
    core::BaseDataLinkIn::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
};

class DataLinkOutPin : public TaskPinGui {
public:

    DataLinkOutPin(core::BaseDataLinkOut::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()) {}

    virtual ~DataLinkOutPin () {}

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseDataContainer::WPtr getDataContainer() override {
        return core::BaseDataContainer::WPtr();
    }

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - 50);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        PinOut::SPtr pin_out = owner->internalData().get_or_create<PinOut>(this,m_owner_node).lock();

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
        auto d = c->getDataContainer().lock();
        if (! d) return false;
        auto owner = m_owner.lock();
        if(!owner) return false;
        return owner->canConnect(c->getTypeInfo());
    }

    void connect(bool type, Connectable * c) override {
        if (type) return;

        auto owner = m_owner.lock();
        if(!owner) return ;

        auto d = c->getDataContainer().lock();
        if (d) owner->connect(d.get());
    }

    void disconnect(bool type, Connectable * c) override {
        if (type) return;

        auto owner = m_owner.lock();
        if(!owner) return ;

        auto d = c->getDataContainer().lock();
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

class DataOutPin : public TaskPinGui {
public:

    DataOutPin(core::BaseDataLinkContainer::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()){}

    virtual ~DataOutPin () {}

    float draw(NodeView * fw,unsigned size) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - 50);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(owner->getName().c_str()).y)/2);

        PinDataOut::SPtr pin_out = owner->internalData().get_or_create<PinOut,PinDataOut>(this,m_owner_node).lock();

        ImGui::Text("%s",owner->getName().c_str());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        int alpha = INVALID_ALPHA;
        if (owner->isValid()) alpha = VALID_ALPHA;

        pin_out->draw(fw,true,alpha);

        return calc;
    }

    const std::type_info & getTypeInfo() const override {
        return m_type_info;
    }

    core::BaseDataContainer::WPtr getDataContainer() override {
        return m_owner;
    }

    bool canConnect(bool /*type*/, Connectable * /*c*/) override { return false; }

    void connect(bool /*type*/, Connectable * /*c*/) override {}

    void disconnect(bool /*type*/, Connectable * /*c*/) override {}

    //Only pins are resposible for draw connection no data
    void draw_links(NodeView * ) override {}

    void getLinks(std::vector<LinkGui*> & ) override {}

private:
    core::BaseDataLinkContainer::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
};

class SignalPin : public TaskPinGui {
public:

    SignalPin(core::Signal::SPtr l,BaseNodeGui * o)
    : m_owner(l)
    , m_owner_node(o)
    , m_type_info(l->getTypeInfo()){}

    float draw(NodeView * fw,unsigned /*size*/) override {
        auto owner = m_owner.lock();
        if(!owner) return 0.0;

        float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

        PinSig::SPtr pin_in = owner->internalData().get_or_create<PinIn,PinSig>(this,m_owner_node).lock();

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

    core::BaseDataContainer::WPtr getDataContainer() override {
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

        auto d = c->getDataContainer().lock();
        if (d) owner->connect(d.get());
    }

    void disconnect(bool type, Connectable * c) override {
        if (!type) return;

        auto owner = m_owner.lock();
        if(!owner) return ;

        auto d = c->getDataContainer().lock();
        if (d) owner->disconnect(d.get());
        else owner->disconnect(NULL);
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
    Signal::WPtr m_owner;
    BaseNodeGui * m_owner_node;
    const std::type_info & m_type_info;
    std::map<core::BaseDataContainer*,std::shared_ptr<LinkGui> > m_internal_link;
};

class DataListInputPin : public TaskPinGui {
public:

   DataListInputPin(core::BaseDataListInput::SPtr l,BaseNodeGui * o)
   : m_owner(l)
   , m_owner_node(o)
   , m_type_info(l->getTypeInfo()){}

   float draw(NodeView * fw,unsigned /*size*/) override {
       auto owner = m_owner.lock();
       if(!owner) return 0.0;

       float calc = ImGui::CalcTextSize(owner->getName().c_str()).x;

       PinList::SPtr pin_in = owner->internalData().get_or_create<PinIn,PinList>(this,m_owner_node).lock();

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

   core::BaseDataContainer::WPtr getDataContainer() override {
       return core::BaseDataContainer::WPtr();
   }

   bool canConnect(bool type, Connectable * c) override {
       if (!type) return false;
//       auto d = c->getDataContainer().lock();
//       if (! d) return false;
       auto owner = m_owner.lock();
       if(!owner) return false;

       return owner->canConnect(c->getTypeInfo());
   }

   void connect(bool type, Connectable * c) override {
       if (!type) return;

       auto owner = m_owner.lock();
       if(!owner) return ;

       auto d = c->getDataContainer().lock();
       if (d) owner->connect(d.get());
   }

   void disconnect(bool type, Connectable * c) override {
       if (!type) return;

       auto owner = m_owner.lock();
       if(!owner) return ;

       auto d = c->getDataContainer().lock();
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
   BaseDataListInput::WPtr m_owner;
   BaseNodeGui * m_owner_node;
   const std::type_info & m_type_info;
   std::map<core::BaseDataContainer*,std::shared_ptr<LinkGui> > m_internal_link;
};

void NodeTaskGui::draw(unsigned cid,NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;

    auto size = ed::GetNodeSize(getId());

    auto alpha = fw->p_alpha.getValue();
    ed::PushStyleColor(ed::StyleColor_NodeBg, fw->p_task_color.getValue());
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

    NodeTaskGui::SPtr data = node->internalData().get<BaseNodeGui,NodeTaskGui>().lock();
    ed::SetNodePosition(getId(),ImVec2(data->getPosition(cid)[0],data->getPosition(cid)[1]));

    ed::BeginNode(m_ID);


    std::string taskType = //std::string("TaskNode<") +
                           node->getClassName()
                           //+ std::string(">")
                           ;


    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - ImGui::CalcTextSize(node->getName().c_str()).x * 0.5 - 10);
    ImGui::TextUnformatted(node->getName().c_str());
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - ImGui::CalcTextSize(taskType.c_str()).x * 0.5 - 10);
    ImGui::TextUnformatted(taskType.c_str());

    ImGui::Spacing();
    ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(size.x - 15, 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

    ImGui::Spacing();

//        ImGui::BeginChild("input", ImVec2(100, 100),ImGuiWindowFlags_NoMove|ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoScrollbar);
//        ImGui::BeginColumns("pins",2,ImGuiOldColumnFlags_GrowParentContentsSize|ImGuiOldColumnFlags_NoResize);
    float sz_signals_in = 0;
    float sz_signals_out = 0;

    ImVec2 pos = ImGui::GetCursorPos();;

//	float signalMaxY = ImGui::GetCursorPosY();

//	ImGui::SetCursorPosY(pos.y);

//	for (auto it = node->getSignalOut().cbegin(); it != node->getSignalOut().cend(); it++)
//	{
//		core::SignalOut *link = *it;
//		SignalPinGui *data_link = link->internalData().get_or_create<SignalPinGui, SignalPinOut>(link);
//		float calc = data_link->draw(fw, size.x);
//		sz_signals_out = std::max(sz_signals_out, calc);

//	}

//	signalMaxY = std::max(signalMaxY, ImGui::GetCursorPosY());
//	ImGui::SetCursorPosY(signalMaxY);


//	if((node->getSignalOut().size() + node->getSignaIn().size()) && (node->getInOutputLinks().size() || (node->getInputLinks().size() + node->getOutputLinks().size())))
//	{
//		ImGui::GetWindowDrawList()->AddRectFilled(
//				ImGui::GetCursorScreenPos(),
//				ImGui::GetCursorScreenPos() + ImVec2(size.x - 15, 0),
//				ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

//		ImGui::Spacing();
//	}


    float sz_inout = 0;

    for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
        core::BaseDataLinkInOut::SPtr link = *it;
        TaskPinGui::SPtr data_link = link->internalData().get_or_create<TaskPinGui,DataLinkInOutPin>(link,this).lock(); //!SEG FAULT
        float calc = data_link->draw(fw,size.x);
        sz_inout = std::max(sz_inout,calc);
    }

    if(node->getInOutputLinks().size() && (node->getInputLinks().size() + node->getOutputLinks().size()) )
    {
        ImGui::GetWindowDrawList()->AddRectFilled(
                ImGui::GetCursorScreenPos(),
                ImGui::GetCursorScreenPos() + ImVec2(size.x - 15, 0),
                ImColor(100, 100, 100), ImGui::GetTextLineHeight() * 0.1f);

        ImGui::Spacing();
    }


    pos = ImGui::GetCursorPos();

    float sz_in = 0;

    for (auto it = node->getSignal().cbegin(); it != node->getSignal().cend(); it++) {
        core::Signal::SPtr link = *it;
        TaskPinGui::SPtr data_link = link->internalData().get_or_create<TaskPinGui, SignalPin>(link,this).lock(); //!SEG FAULT
        float calc = data_link->draw(fw, size.x);
        sz_in = std::max(sz_in, calc);
    }

    for (auto it = node->getDataListInput().cbegin(); it != node->getDataListInput().cend(); it++) {
        core::BaseDataListInput::SPtr link = *it;
        TaskPinGui::SPtr data_link = link->internalData().get_or_create<TaskPinGui, DataListInputPin>(link,this).lock(); //!SEG FAULT
        float calc = data_link->draw(fw, size.x);
        sz_in = std::max(sz_in, calc);
    }

    for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        core::BaseDataLinkIn::SPtr link = *it;
        TaskPinGui::SPtr data_link = link->internalData().get_or_create<TaskPinGui,DataLinkInPin>(link,this).lock();
        float calc = data_link->draw(fw,size.x);
        sz_in = std::max(sz_in,calc);
    }

    ImGui::SetCursorPosY(pos.y);
    float sz_out = 0;

    for (auto it=node->getOutputData().cbegin();it!=node->getOutputData().cend();it++) {
        core::BaseDataLinkContainer::SPtr data = *it;
        TaskPinGui::SPtr data_link = data->internalData().get_or_create<TaskPinGui,DataOutPin>(data,this).lock();
        float calc = data_link->draw(fw,size.x);
        sz_out = std::max(sz_out,calc);
    }

    for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
        core::BaseDataLinkOut::SPtr link = *it;
        TaskPinGui::SPtr data_link = link->internalData().get_or_create<TaskPinGui,DataLinkOutPin>(link,this).lock();
        float calc = data_link->draw(fw,size.x);
        sz_out = std::max(sz_out,calc);
    }

    ImGui::SetCursorPos(pos);
    ImGui::Dummy(ImVec2(std::max(std::max(sz_in+sz_out+100,sz_inout+70),sz_signals_in+sz_signals_out+100),1));

    ed::EndNode();

    ImGui::PopStyleVar();
    ed::PopStyleColor();
}

void NodeTaskGui::draw_links(unsigned , NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;

    for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
        core::BaseDataLinkInOut::SPtr link = *it;
        TaskPinGui::SPtr data_link = link->internalData().get_or_create<TaskPinGui,DataLinkInOutPin>(link,this).lock();
        data_link->draw_links(fw);
    }

    for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        core::BaseDataLinkIn::SPtr link = *it;
        TaskPinGui::SPtr data_link = link->internalData().get_or_create<TaskPinGui,DataLinkInPin>(link,this).lock(); //!SEG FAULT
        data_link->draw_links(fw);
    }

    for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
       core::BaseDataLinkOut::SPtr link = *it;
        TaskPinGui::SPtr data_link = link->internalData().get_or_create<TaskPinGui,DataLinkOutPin>(link,this).lock();
        data_link->draw_links(fw);
    }

    for (auto it=node->getOutputData().cbegin();it!=node->getOutputData().cend();it++) {
        core::BaseDataLinkContainer::SPtr link = *it;
        TaskPinGui::SPtr data_link = link->internalData().get_or_create<TaskPinGui,DataOutPin>(link,this).lock();
        data_link->draw_links(fw);
    }

    for (auto it=node->getSignal().cbegin();it!=node->getSignal().cend();it++) {
        core::Signal::SPtr link = *it;
        TaskPinGui::SPtr data_link = link->internalData().get_or_create<TaskPinGui,SignalPin>(link,this).lock(); //!SEG FAULT
        data_link->draw_links(fw);
    }

    for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
        core::BaseDataListInput::SPtr link = *it;
        TaskPinGui::SPtr data_link = link->internalData().get_or_create<TaskPinGui,DataListInputPin>(link,this).lock(); //!SEG FAULT
        data_link->draw_links(fw);
    }
}

}
