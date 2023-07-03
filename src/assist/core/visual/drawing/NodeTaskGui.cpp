#include <assist/core/visual/drawing/NodeTaskGui.h>
#include <assist/core/visual/NodeView.h>



namespace assist::visual {

class TaskPinGui : public core::InternalDataContainer::InternalData, public virtual Connectable {
public :

    virtual ~TaskPinGui() {}

    virtual float draw(NodeView * fw,unsigned size) = 0;

    virtual void draw_links(NodeView * ) = 0;

    virtual std::string getInternalDataName() { return "TaskPinGui"; }
};

class DataLinkInOutPin : public TaskPinGui {
public:

    DataLinkInOutPin(core::BaseDataLinkInOut * l)
    : m_owner(l) {}

    virtual ~DataLinkInOutPin () = default;

    float draw(NodeView * fw,unsigned size) override {
        PinIn * pin_in = m_owner->internalData().get_or_create<PinIn>(this);
        PinDataOut * pin_out = m_owner->internalData().get_or_create<PinOut,PinDataOut>(this);

//        std::cout << "LINK " << m_linkID.AsPointer<void*>() << " : " << pin_in->getId().AsPointer<void*>() << " | " << pin_out->getId().AsPointer<void*>() << std::endl;

        float calc = ImGui::CalcTextSize(m_owner->getName().c_str()).x;

        bool connected = m_owner->isConnected();
        int alpha = INVALID_ALPHA;
        if (m_owner->isConnectedToData() && m_owner->getLinked()->isValid()) alpha = VALID_ALPHA;

        float posX = ImGui::GetCursorPosX();
        pin_in->draw(fw,connected,alpha);
        ImGui::SameLine(0);


        ImGui::SetCursorPosX(posX + (size - calc) * 0.5 - 10);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(m_owner->getName().c_str()).y)/2);

        ImGui::Text("%s",m_owner->getName().c_str());
        ImGui::SameLine(0);

        ImGui::SetCursorPosY(initY);
        ImGui::SetCursorPosX(posX + size - 42);
        pin_out->draw(fw,m_owner->isConnectedToData(),alpha);

        return calc;
    }

    core::BaseDataContainer * getData() override { return m_owner; }

    bool canConnect(Connectable * c) override {
        if (c->getData()==NULL) return false;
        return m_owner->canConnect(c->getData());
    }

    void connect(Connectable * c) override {
        m_owner->connect(c->getData());
    }

    void disconnect(Connectable * ) {
        m_owner->disconnect();
    }

    void draw_links(NodeView * n) override {
        m_internal_link.set_links(m_owner,m_owner->getLinked());
        m_internal_link.draw_link(n);
    }

    const std::type_info & getTypeInfo() const { return m_owner->getTypeInfo(); }

private:
    LinkGui m_internal_link;
    core::BaseDataLinkInOut * m_owner;
};

class DataLinkInPin : public TaskPinGui {
public:

    DataLinkInPin(core::BaseDataLinkIn * l)
    : m_owner(l) {}

    virtual ~DataLinkInPin () = default;

    core::BaseDataContainer * getData() override { return NULL; }

    float draw(NodeView * fw,unsigned ) override {
        float calc = ImGui::CalcTextSize(m_owner->getName().c_str()).x;

        PinIn * pin_in = m_owner->internalData().get_or_create<PinIn>(this);

        bool connected = m_owner->isConnected();
        int alpha = INVALID_ALPHA;
        if (connected && m_owner->getLinked()->isValid()) alpha = VALID_ALPHA;
        pin_in->draw(fw,m_owner->isConnected(),alpha);

        ImGui::SameLine(0);
        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(m_owner->getName().c_str()).y)/2);


        ImGui::Text("%s",m_owner->getName().c_str());

        return calc;
    }

    void draw_links(NodeView * n) override {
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

        m_internal_link.set_links(m_owner,m_owner->getLinked());
        m_internal_link.draw_link(n);
    }

    bool canConnect(Connectable * c) override {
        if (c->getData()==NULL) return false;
        return m_owner->canConnect(c->getData());
    }

    void connect(Connectable * c) override {
        m_owner->connect(c->getData());
    }

    void disconnect(Connectable * ) {
        m_owner->disconnect();
    }

    const std::type_info & getTypeInfo() const { return m_owner->getTypeInfo(); }

private:
    LinkGui m_internal_link;
    core::BaseDataLinkIn * m_owner;
};

class DataLinkOutPin : public TaskPinGui {
public:

    DataLinkOutPin(core::BaseDataLinkOut * l)
    : m_owner(l) {}

    virtual ~DataLinkOutPin () {}

    core::BaseDataContainer * getData() override { return NULL; }

    float draw(NodeView * fw,unsigned size) override {
        float calc = ImGui::CalcTextSize(m_owner->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - 50);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(m_owner->getName().c_str()).y)/2);

        PinOut * pin_out = m_owner->internalData().get_or_create<PinOut>(this);

        ImGui::Text("%s",m_owner->getName().c_str());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        bool connected = m_owner->isConnected();
        int alpha = INVALID_ALPHA;
        if (connected && m_owner->getLinked()->isValid()) alpha = VALID_ALPHA;

        pin_out->draw(fw,connected,alpha);

        return calc;
    }

    bool canConnect(Connectable * c) override {
        if (c->getData()==NULL) return false;
        return m_owner->canConnect(c->getData());
    }

    void connect(Connectable * c) override {
        m_owner->connect(c->getData());
    }

    void disconnect(Connectable * ) override {
        m_owner->disconnect();
    }

    void draw_links(NodeView * n) override {
        m_internal_link.set_links(m_owner->getLinked(),m_owner);
        m_internal_link.draw_link(n);
    }

    const std::type_info & getTypeInfo() const { return m_owner->getTypeInfo(); }

private:
    core::BaseDataLinkOut * m_owner;
    LinkGui m_internal_link;
};

class DataOutPin : public TaskPinGui {
public:

    DataOutPin(core::BaseDataLinkContainer * l)
    : m_owner(l) {}

    virtual ~DataOutPin () = default;

    float draw(NodeView * fw,unsigned size) override {
        float calc = ImGui::CalcTextSize(m_owner->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - 50);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(m_owner->getName().c_str()).y)/2);

        PinDataOut * pin_out = m_owner->internalData().get_or_create<PinOut,PinDataOut>(this);

        ImGui::Text("%s",m_owner->getName().c_str());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        int alpha = INVALID_ALPHA;
        if (m_owner->isValid()) alpha = VALID_ALPHA;

        pin_out->draw(fw,true,alpha);

        return calc;
    }

    core::BaseDataContainer * getData() override { return m_owner; }

    bool canConnect(Connectable * c) override {
        if (c->getData()!=NULL) return false;
        return c->canConnect(this);
    }

    void connect(Connectable * c) override {
        c->connect(this);
    }

    void disconnect(Connectable *) override {}

    //Only pins are resposible for draw connection no data
    void draw_links(NodeView * ) override {}

    const std::type_info & getTypeInfo() const { return m_owner->getTypeInfo(); }

//    core::BaseDataLinkContainer * getData() { return m_link; }

private:
    core::BaseDataLinkContainer * m_owner;
};

class SignalPin : public TaskPinGui {
public:

    SignalPin(core::Signal * l)
    : m_owner(l) {}

    float draw(NodeView * fw,unsigned /*size*/) override {
        float calc = ImGui::CalcTextSize(m_owner->getName().c_str()).x;

        PinSig * pin_in = m_owner->internalData().get_or_create<PinIn,PinSig>(this);

        pin_in->draw(fw,m_owner->getLinked().size());
        ImGui::SameLine(0);


        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(m_owner->getName().c_str()).y)/2);

        ImGui::Text("%s",m_owner->getName().c_str());
//		ImGui::SetCursorPosY(initY);

        return calc;
    }

    core::BaseDataContainer * getData() override { return NULL; }

    bool canConnect(Connectable * c) override {
        return c->getData()!=NULL;
    }

    void connect(Connectable * c) override {
        m_owner->connect(c->getData());
    }

    void draw_links(NodeView * n) override {
        std::set<core::BaseDataContainer*> toerase;
        for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
            if (!m_owner->isConnected(it->first))
                toerase.insert(it->first);
        }

        for (auto it=toerase.cbegin();it!=toerase.cend();it++) {
            m_internal_link.erase(*it);
        }

        for (auto it=m_owner->getLinked().cbegin();it!=m_owner->getLinked().cend();it++) {
            auto link = m_internal_link.find(*it);
            if (link == m_internal_link.cend()) {
                std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui());
                sptr->set_links(m_owner,*it);
                sptr->draw_link(n);
                m_internal_link[*it] = sptr;
            } else {
                link->second->set_links(m_owner,*it);
                link->second->draw_link(n);
            }
        }
    }

    void disconnect(Connectable * c) override {
        m_owner->disconnect(c->getData());
    }

    const std::type_info & getTypeInfo() const { return m_owner->getTypeInfo(); }

private:
    Signal * m_owner;
    std::map<core::BaseDataContainer*,std::shared_ptr<LinkGui> > m_internal_link;
};


class DataListInputPin : public TaskPinGui {
public:

   DataListInputPin(core::BaseDataListInput * l)
   : m_owner(l) {}

   float draw(NodeView * fw,unsigned /*size*/) override {
       float calc = ImGui::CalcTextSize(m_owner->getName().c_str()).x;

       PinList * pin_in = m_owner->internalData().get_or_create<PinIn,PinList>(this);

       pin_in->draw(fw,m_owner->getLinked().size());
       ImGui::SameLine(0);


       const int s_PinIconSize = 24;
       float initY = ImGui::GetCursorPosY() ;
       ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(m_owner->getName().c_str()).y)/2);

       ImGui::Text("%s",m_owner->getName().c_str());
//		ImGui::SetCursorPosY(initY);

       return calc;
   }

   core::BaseDataContainer * getData() override { return NULL; }

   bool canConnect(Connectable * c) override {
       if (c->getData()==NULL) return false;
       return m_owner->canConnect(c->getData());
   }

   void connect(Connectable * c) override {
       m_owner->connect(c->getData());
   }

   void draw_links(NodeView * n) override {
       std::set<core::BaseDataContainer*> toerase;
       for (auto it=m_internal_link.cbegin();it!=m_internal_link.cend();it++) {
           if (!m_owner->isConnected(it->first))
               toerase.insert(it->first);
       }

       for (auto it=toerase.cbegin();it!=toerase.cend();it++) {
           m_internal_link.erase(*it);
       }

       for (auto it=m_owner->getLinked().cbegin();it!=m_owner->getLinked().cend();it++) {
           auto link = m_internal_link.find(*it);
           if (link == m_internal_link.cend()) {
               std::shared_ptr<LinkGui> sptr = std::shared_ptr<LinkGui>(new LinkGui());
               sptr->set_links(m_owner,*it);
               sptr->draw_link(n);
               m_internal_link[*it] = sptr;
           } else {
               link->second->set_links(m_owner,*it);
               link->second->draw_link(n);
           }
       }
   }

   void disconnect(Connectable * c) override {
       m_owner->disconnect(c->getData());
   }

   const std::type_info & getTypeInfo() const { return m_owner->getTypeInfo(); }

private:
   BaseDataListInput * m_owner;
   std::map<core::BaseDataContainer*,std::shared_ptr<LinkGui> > m_internal_link;
};

void NodeTaskGui::draw(NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;

    auto size = ed::GetNodeSize(getId());

    auto alpha = fw->p_alpha.getValue();
    ed::PushStyleColor(ed::StyleColor_NodeBg, fw->p_task_color.getValue());
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

    NodeTaskGui* data = node->internalData().get<BaseNodeGui,NodeTaskGui>();
    ed::SetNodePosition(getId(),ImVec2(data->getPosition()[0],data->getPosition()[1]));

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
        core::BaseDataLinkInOut * link = *it;
        TaskPinGui * data_link = link->internalData().get_or_create<TaskPinGui,DataLinkInOutPin>(link); //!SEG FAULT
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
        core::Signal *link = *it;
        TaskPinGui *data_link = link->internalData().get_or_create<TaskPinGui, SignalPin>(link); //!SEG FAULT
        float calc = data_link->draw(fw, size.x);
        sz_in = std::max(sz_in, calc);
    }

    for (auto it = node->getDataListInput().cbegin(); it != node->getDataListInput().cend(); it++) {
        core::BaseDataListInput *link = *it;
        TaskPinGui *data_link = link->internalData().get_or_create<TaskPinGui, DataListInputPin>(link); //!SEG FAULT
        float calc = data_link->draw(fw, size.x);
        sz_in = std::max(sz_in, calc);
    }

    for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        core::BaseDataLinkIn * link = *it;
        TaskPinGui * data_link = link->internalData().get_or_create<TaskPinGui,DataLinkInPin>(link);
        float calc = data_link->draw(fw,size.x);
        sz_in = std::max(sz_in,calc);
    }

    ImGui::SetCursorPosY(pos.y);
    float sz_out = 0;

    for (auto it=node->getOutputData().cbegin();it!=node->getOutputData().cend();it++) {
        core::BaseDataLinkContainer * data = *it;
        TaskPinGui * data_link = data->internalData().get_or_create<TaskPinGui,DataOutPin>(data);
        float calc = data_link->draw(fw,size.x);
        sz_out = std::max(sz_out,calc);
    }

    for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
        core::BaseDataLinkOut * link = *it;
        TaskPinGui * data_link = link->internalData().get_or_create<TaskPinGui,DataLinkOutPin>(link);
        float calc = data_link->draw(fw,size.x);
        sz_out = std::max(sz_out,calc);
    }

    ImGui::SetCursorPos(pos);
    ImGui::Dummy(ImVec2(std::max(std::max(sz_in+sz_out+100,sz_inout+70),sz_signals_in+sz_signals_out+100),1));

    ed::EndNode();

    ImGui::PopStyleVar();
    ed::PopStyleColor();
}

void NodeTaskGui::draw_links(NodeView * fw) {
    auto node = m_node.lock();
    if (!node) return;

    for (auto it=node->getInOutputLinks().cbegin();it!=node->getInOutputLinks().cend();it++) {
        core::BaseDataLinkInOut * link = *it;
        TaskPinGui * data_link = link->internalData().get_or_create<TaskPinGui,DataLinkInOutPin>(link);
        data_link->draw_links(fw);
    }

    for (auto it=node->getInputLinks().cbegin();it!=node->getInputLinks().cend();it++) {
        core::BaseDataLinkIn * link = *it;
        TaskPinGui * data_link = link->internalData().get_or_create<TaskPinGui,DataLinkInPin>(link); //!SEG FAULT
        data_link->draw_links(fw);
    }

    for (auto it=node->getOutputLinks().cbegin();it!=node->getOutputLinks().cend();it++) {
       core::BaseDataLinkOut * link = *it;
        TaskPinGui * data_link = link->internalData().get_or_create<TaskPinGui,DataLinkOutPin>(link);
        data_link->draw_links(fw);
    }

    for (auto it=node->getOutputData().cbegin();it!=node->getOutputData().cend();it++) {
        core::BaseDataLinkContainer * link = *it;
        TaskPinGui * data_link = link->internalData().get_or_create<TaskPinGui,DataOutPin>(link);
        data_link->draw_links(fw);
    }

    for (auto it=node->getSignal().cbegin();it!=node->getSignal().cend();it++) {
        core::Signal * link = *it;
        TaskPinGui * data_link = link->internalData().get_or_create<TaskPinGui,SignalPin>(link); //!SEG FAULT
        data_link->draw_links(fw);
    }

    for (auto it=node->getDataListInput().cbegin();it!=node->getDataListInput().cend();it++) {
        core::BaseDataListInput * link = *it;
        TaskPinGui * data_link = link->internalData().get_or_create<TaskPinGui,DataListInputPin>(link); //!SEG FAULT
        data_link->draw_links(fw);
    }
}

}
