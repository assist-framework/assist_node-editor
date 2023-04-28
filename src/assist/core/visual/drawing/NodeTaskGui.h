#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/core/visual/drawing/DataNodeGui.h>
#include <assist/core/visual/node-editor.h>


namespace assist::visual {


class DataLinkInOut : public DataLinkGui, public DataLinkInput {
public:

    DataLinkInOut(core::BaseDataLinkInOut * l)
			: m_linkID(this) { m_link = l; }


	virtual ~DataLinkInOut () = default;


	float draw(NodeView * fw,unsigned size) override {
		PinIn * pin_in = m_link->internalData().get_or_create<PinIn>(this);
		PinOut * pin_out = m_link->internalData().get_or_create<PinOut>(this);

//        std::cout << "LINK " << m_linkID.AsPointer<void*>() << " : " << pin_in->getId().AsPointer<void*>() << " | " << pin_out->getId().AsPointer<void*>() << std::endl;

		float calc = ImGui::CalcTextSize(m_link->getName().c_str()).x;

		float posX = ImGui::GetCursorPosX();
        pin_in->draw(fw,true);
		ImGui::SameLine(0);


		ImGui::SetCursorPosX(posX + (size - calc) * 0.5 - 10);

		const int s_PinIconSize = 24;
		float initY = ImGui::GetCursorPosY() ;
		ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(m_link->getName().c_str()).y)/2);

        ImGui::Text("%s",m_link->getName().c_str());
		ImGui::SameLine(0);

		ImGui::SetCursorPosY(initY);
		ImGui::SetCursorPosX(posX + size - 42);
        pin_out->draw(fw,m_link->isConnected());

		return calc;
	}

    bool canConnect(Connectable * c) override;

    void connect(Connectable * c) override;

	void draw_links(NodeView * ) override {
		if (m_link->getLinked() == NULL) return;

		GuiPinData * pin_in = m_link->internalData().get<PinIn>();
		if (pin_in == NULL) return;

		PinOut * pin_out = m_link->getLinked()->internalData().get<PinOut>();
		if (pin_out == NULL) return;

		ImColor color_link(255,255,255);

//		if(m_link->hasOption(core::LinkOption::NO_CALLBACK))
			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);
//		else
//			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);

	}

	void disconnect() override
	{
		m_link->disconnect();
	}

	core::BaseDataLink* getLink()
	{
		return m_link;
	}

	const std::type_info & getTypeInfo() const { return m_link->getTypeInfo(); }

private:
	ed::LinkId m_linkID;
};


class DataLinkIn : public DataLinkGui, public DataLinkInput {
public:

    DataLinkIn(core::BaseDataLinkIn * l)
    : m_linkID(this) { m_link = l;}

	virtual ~DataLinkIn () = default;

    float draw(NodeView * fw,unsigned ) override {
        float calc = ImGui::CalcTextSize(m_link->getName().c_str()).x;

        PinIn * pin_in = m_link->internalData().get_or_create<PinIn>(this);

		core::TaskNode* taskOwner = dynamic_cast<core::TaskNode*>(m_link->getOwner());
		if(taskOwner )
		{
			pin_in->draw(fw,m_link->isConnected(),(taskOwner->getExecuteMap().find(m_link) != taskOwner->getExecuteMap().cend()) ? 255 : 150);
		}
		else
        	pin_in->draw(fw,m_link->isConnected());


        ImGui::SameLine(0);
		const int s_PinIconSize = 24;
		float initY = ImGui::GetCursorPosY() ;
		ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(m_link->getName().c_str()).y)/2);


		ImGui::Text("%s",m_link->getName().c_str());

        return calc;
    }

    void draw_links(NodeView * ) override {
        if (m_link->getLinked() == NULL) return;

        GuiPinData * pin_in = m_link->internalData().get<PinIn>();

        if (pin_in == NULL) return;

        PinOut * pin_out = m_link->getLinked()->internalData().get<PinOut>();

        if (pin_out == NULL) return;


        ImColor color_link(255,255,255);
        ImColor color_link_noCallBack(100,100,100);
//		if(m_link->hasOption(core::LinkOption::NO_CALLBACK))

		core::TaskNode* taskOwner = dynamic_cast<core::TaskNode*>(m_link->getOwner());
		if((taskOwner && (taskOwner->getExecuteMap().find(m_link)!=taskOwner->getExecuteMap().cend())) || !taskOwner)
		{
			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);
		}
		else
			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link_noCallBack, 2.0f);
//		else
//			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);

    }

    bool canConnect(Connectable * c) override;

    void connect(Connectable * c) override;

    void disconnect() override {
        m_link->disconnect();
    }

    const std::type_info & getTypeInfo() const { return m_link->getTypeInfo(); }

private:
    ed::LinkId m_linkID;
};

class DataLinkOut : public DataLinkGui {
public:

    DataLinkOut(core::BaseDataLinkOut * l)
    : m_linkID(this) {  m_link = l; }

	virtual ~DataLinkOut () = default;


    float draw(NodeView * fw,unsigned size) override {
        float calc = ImGui::CalcTextSize(m_link->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - 50);

		const int s_PinIconSize = 24;
		float initY = ImGui::GetCursorPosY() ;
		ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(m_link->getName().c_str()).y)/2);




		PinOut * pin_out = m_link->internalData().get_or_create<PinOut>(this);

        ImGui::Text("%s",m_link->getName().c_str());
        ImGui::SameLine(0);
		ImGui::SetCursorPosY(initY);


		pin_out->draw(fw,m_link->isConnected());


        return calc;
    }

    bool canConnect(Connectable * c) override {
        if (auto node = dynamic_cast<DataNodeGui*>(c)) {
            return m_link->canConnect(node->getDataNode());
        }
        return false;
    }

    void connect(Connectable * c) override {
        if (auto node = dynamic_cast<DataNodeGui*>(c)) {
            m_link->connect(node->getDataNode());
        }
    }

    void disconnect() override {
        m_link->disconnect();
    }

    void draw_links(NodeView * ) override {
        if (m_link->getLinked() == NULL) return;

        GuiPinData * pin_out = m_link->internalData().get<PinOut>();

        if (pin_out == NULL) return;

        PinIn * pin_in = m_link->getLinked()->internalData().get<PinIn>();

        if (pin_in == NULL) return;

		ImColor color_link(255,255,255);
		ImColor color_link_noCallBack(100,100,100);
//		if(m_link->hasOption(core::LinkOption::NO_CALLBACK))
			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);
//		else
//			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);

	}

    const std::type_info & getTypeInfo() const { return m_link->getTypeInfo(); }

private:
   core::BaseDataLinkOut * m_link;
    ed::LinkId m_linkID;
};

class DataOut : public DataLinkGui {
public:

    DataOut(core::BaseDataLinkContainer * l)
    : m_link(l)
    , m_linkID(this) {}

    virtual ~DataOut () = default;

    float draw(NodeView * fw,unsigned size) override {
        float calc = ImGui::CalcTextSize(m_link->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - 50);

        const int s_PinIconSize = 24;
        float initY = ImGui::GetCursorPosY() ;
        ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(m_link->getName().c_str()).y)/2);

        DataPinOut * pin_out = m_link->internalData().get_or_create<PinOut,DataPinOut>(this);

        ImGui::Text("%s",m_link->getName().c_str());
        ImGui::SameLine(0);
        ImGui::SetCursorPosY(initY);

        pin_out->draw(fw,false);

        return calc;
    }

    bool canConnect(Connectable * c) override {
        if (dynamic_cast<DataLinkIn*>(c))
            return c->canConnect(this);

        if (auto node = dynamic_cast<DataNodeGui*>(c)) {
            return m_link->canConnect(node->getDataNode());
        }

        return false;
    }

    void connect(Connectable * c) override {
        if (dynamic_cast<DataLinkIn*>(c))
            return c->connect(this);

        if (auto node = dynamic_cast<DataNodeGui*>(c)) {
            m_link->connect(node->getDataNode());
        }
    }

    void disconnect() override {
        m_link->disconnect();
    }

    void draw_links(NodeView * ) override {
        if (m_link->getLinked() == NULL) return;

        GuiPinData * pin_out = m_link->internalData().get<PinOut>();

        if (pin_out == NULL) return;

        PinIn * pin_in = m_link->getLinked()->internalData().get<PinIn>();

        if (pin_in == NULL) return;

        ImColor color_link(255,255,255);
        ImColor color_link_noCallBack(100,100,100);
//		if(m_link->hasOption(core::LinkOption::NO_CALLBACK))
            ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);
//		else
//			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);
    }

    const std::type_info & getTypeInfo() const { return m_link->getTypeInfo(); }

    core::BaseDataLinkContainer * getData() { return m_link; }

private:
    core::BaseDataLinkContainer * m_link;
    ed::LinkId m_linkID;
};

class SignalPinIn : public SignalPinGui {
public:

	SignalPinIn(core::SignalIn * l)
			: SignalPinGui(l) {}

    float draw(NodeView * fw,unsigned /*size*/) override {
		float calc = ImGui::CalcTextSize(m_owner->getName().c_str()).x;

		SigPinIn * pin_in = m_owner->internalData().get_or_create<SigPinIn>(this);

		pin_in->draw(fw,getOwner()->getLinked().size());
		ImGui::SameLine(0);


		const int s_PinIconSize = 24;
		float initY = ImGui::GetCursorPosY() ;
		ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(m_owner->getName().c_str()).y)/2);

		ImGui::Text("%s",m_owner->getName().c_str());
//		ImGui::SetCursorPosY(initY);

		return calc;
	}

    virtual void draw_links(NodeView * ) {}

	bool canConnect(Connectable * c) override {
		if (auto node = dynamic_cast<SignalPinGui*>(c)) {
			return m_owner->canConnect(node->getOwner());
		}
		return false;
	}

	void connect(Connectable * c) override {
		if (auto node = dynamic_cast<SignalPinGui*>(c)) {
			m_owner->connect(node->getOwner());
		}
	}

	const std::type_info & getTypeInfo() const { return m_owner->getTypeInfo(); }


};

class SignalPinOut : public SignalPinGui {
public:

	SignalPinOut(core::SignalOut * l)
			: SignalPinGui(l) {}


	float draw(NodeView * fw,unsigned size) override {
		float calc = ImGui::CalcTextSize(m_owner->getName().c_str()).x;
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - 50);


		const int s_PinIconSize = 24;
		float initY = ImGui::GetCursorPosY() ;
		ImGui::SetCursorPosY(initY + (s_PinIconSize - ImGui::CalcTextSize(m_owner->getName().c_str()).y)/2);

		SigPinOut * pin_out = m_owner->internalData().get_or_create<SigPinOut>(this);

		ImGui::Text("%s",m_owner->getName().c_str());
		ImGui::SameLine(0);
		ImGui::SetCursorPosY(initY);

		pin_out->draw(fw,getOwner()->getLinked().size());

		return calc;
	}

	bool canConnect(Connectable * c) override {
		if (auto node = dynamic_cast<SignalPinGui*>(c)) {
			return m_owner->canConnect(node->getOwner());
		}
		return false;
	}

	void connect(Connectable * c) override {
		if (auto node = dynamic_cast<SignalPinGui*>(c)) {
			m_owner->connect(node->getOwner());
		}
	}


	void removeLink(SignalLinkGui* id)
	{
		core::helper::Scheduler::executeLater([this,id]()
	  	{;
			m_linkGui.erase(id);
			delete id;
		  });
	}


	void draw_links(NodeView * ) override
	{
		if (!(m_owner->getLinked().size())) return;

		for(auto ins : m_owner->getLinked())
		{
			bool present = false;
			for(auto links : m_linkGui)
			{
				present |= links->getDest() == ins;
			}
			if(!present)
				m_linkGui.insert(new SignalLinkGui(ins,m_owner));
		}

		for(auto links : m_linkGui)
		{
			links->draw_links(NULL);
		}

	}

	const std::type_info & getTypeInfo() const { return m_owner->getTypeInfo(); }

private:

	std::set<SignalLinkGui*> m_linkGui;
};

class NodeTaskGui : public BaseNodeGui {
public:

    NodeTaskGui(core::TaskNode * node)
    : m_node(node) {
        m_show_temrinal = false;
    }

    virtual ~NodeTaskGui() { }

    void draw(NodeView * fw) override;

    void draw_links(NodeView * fw) override {
        for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
           core::BaseDataLinkInOut * link = *it;
            DataLinkGui * data_link = link->internalData().get_or_create<DataLinkGui,DataLinkInOut>(link);
            data_link->draw_links(fw);
        }

        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
           core::BaseDataLinkIn * link = *it;
            DataLinkGui * data_link = link->internalData().get_or_create<DataLinkGui,DataLinkIn>(link); //!SEG FAULT
            data_link->draw_links(fw);
        }

        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
           core::BaseDataLinkOut * link = *it;
            DataLinkGui * data_link = link->internalData().get_or_create<DataLinkGui,DataLinkOut>(link);
            data_link->draw_links(fw);
        }

        for (auto it=m_node->getOutputData().cbegin();it!=m_node->getOutputData().cend();it++) {
            core::BaseDataLinkContainer * link = *it;
            DataLinkGui * data_link = link->internalData().get_or_create<DataLinkGui,DataOut>(link);
            data_link->draw_links(fw);
        }

        for (auto it=m_node->getSignaIn().cbegin();it!=m_node->getSignaIn().cend();it++) {
           core::SignalIn * link = *it;
			SignalPinGui * data_link = link->internalData().get_or_create<SignalPinGui,SignalPinIn>(link); //!SEG FAULT
            data_link->draw_links(fw);
        }

        for (auto it=m_node->getSignalOut().cbegin();it!=m_node->getSignalOut().cend();it++) {
           core::SignalOut * link = *it;
			SignalPinGui * data_link = link->internalData().get_or_create<SignalPinGui,SignalPinOut>(link);
            data_link->draw_links(fw);
        }



    }

    void show_terminal() {
        if (!ImGui::Begin("Terminal", &m_show_temrinal)) {
            ImGui::End();
            return;
        }

        ImGui::End();
    }

    void dragAction(NodeView * /*fw*/) override {
        auto pos = ed::GetNodePosition(getId());
        setPosition(pos.x,pos.y);
    }

    core::BaseNode * getNode() override { return m_node; }

private:
    core::TaskNode * m_node;
    float m_right_column;
    bool m_show_temrinal;
};

}

