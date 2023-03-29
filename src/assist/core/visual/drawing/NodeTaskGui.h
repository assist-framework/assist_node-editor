#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/core/visual/drawing/BaseNodeGui.h>
#include <imgui_node_editor_internal.h>
#include <assist/core/visual/drawing/DataNodeGui.h>

namespace assist::visual {

//class BaseConnection : public core::InternalDataContainer::InternalData {
//public:

//        BaseConnection(core::BaseDataLink * link)
//    : m_link(link)
//    , m_ID(this) {}

//    virtual ~BaseConnection() {
//        std::cout << "DELETE" << std::endl;
//    }

//    void disconnect() {
//        std::cout << "DISCONNECT" << std::endl;
////        m_in->disconnect(m_out);
//        m_link->disconnect();
//    }

//    virtual void draw(FlowView * /*fw*/) {
//        if (m_link->getLinked() == NULL) return;

//        DataNodeGui * node_gui = m_link->getLinked()->internalData().get<BaseNodeGui,DataNodeGui>();

//        if (node_gui == NULL) return;

//        GuiPinData * task_pin = m_link->internalData().get<GuiPinData>();
//        ImColor color_link(255,255,255);

//        internalDraw(task_pin->getId(),
//                     node_gui->getOutputPin()->getId(),
//                     color_link);
//    }

//protected:
//    virtual void internalDraw(ed::PinId pin1,ed::PinId pin2,const ImColor & color_link) = 0;

//   core::BaseDataLink * m_link;
//    ed::LinkId m_ID;
//};

//class InputConnection : public BaseConnection {
//public:
//    InputConnection(core::BaseDataLink * link)
//    : BaseConnection(link) {}

//    void internalDraw(ed::PinId pin1,ed::PinId pin2,const ImColor & color_link) override {
//        ed::Link(m_ID,pin1,pin2,color_link, 2.0f);
//    }
//};

//class OutputConnection : public BaseConnection {
//public:
//    OutputConnection(core::BaseDataLink * link)
//    : BaseConnection(link) {}

//    void internalDraw(ed::PinId pin1,ed::PinId pin2,const ImColor & color_link) override {
//        ed::Link(m_ID,pin2,pin1,color_link, 2.0f);
//    }
//};

//class InOutConnection : public BaseConnection {
//public:
//    InOutConnection(core::BaseDataLink * link)
//    : BaseConnection(link) {}

//    void internalDraw(ed::PinId pin1,ed::PinId pin2,const ImColor & color_link) override {
//        ed::Link(m_ID,pin1,pin2,color_link, 2.0f);
//    }

//    virtual void draw(FlowView * /*fw*/) override {
//        if (m_link->getLinked() == NULL) return;
//        GuiPinData * task_pin = m_link->internalData().get<TaskPinGuiInOutput_in>();
//        ImColor color_link(255,255,255);

//        if (dynamic_cast<BaseDataLink*>(m_link->getLinked())) //If it is a link
//        {
//            GuiPinData * node_gui = m_link->getLinked()->internalData().get<TaskPinGuiInOutput_out>();

//            if (node_gui == NULL) return;

//            internalDraw(task_pin->getId(),
//                         node_gui->getId(),
//                         color_link);
//        }
//        else
//        {
//            DataNodeGui * node_gui = m_link->getLinked()->internalData().get<BaseNodeGui,DataNodeGui>();

//            if (node_gui == NULL) return;

//            internalDraw(task_pin->getId(),
//                         node_gui->getOutputPin()->getId(),
//                         color_link);
//        }
//    }
//};

class DataLinkInOut : public DataLinkGui {
public:

	DataLinkInOut(core::BaseDataLinkInOut * l)
			: m_link(l)
			, m_linkID(this) {}

	float draw(FlowView * fw,unsigned size) override {
		PinIn * pin_in = m_link->internalData().get_or_create<PinIn>(this);
		PinOut * pin_out = m_link->internalData().get_or_create<PinOut>(this);

//        std::cout << "LINK " << m_linkID.AsPointer<void*>() << " : " << pin_in->getId().AsPointer<void*>() << " | " << pin_out->getId().AsPointer<void*>() << std::endl;

		float calc = ImGui::CalcTextSize(m_link->getName().c_str()).x;

		float posX = ImGui::GetCursorPosX();
		pin_in->draw(fw,!(m_link->hasOption(core::LinkOption::NO_CALLBACK)));
		ImGui::SameLine(0);
		ImGui::SetCursorPosX(posX + (size - calc) * 0.5 - 10);
        ImGui::Text(m_link->getName().c_str());
		ImGui::SameLine(0);
		ImGui::SetCursorPosX(posX + size - 40);
		pin_out->draw(fw,!(m_link->hasOption(core::LinkOption::NO_CALLBACK)));

		return calc;
	}

	bool canConnect(Connectable * c) override {
		if (auto node = dynamic_cast<DataNodeGui*>(c)) {
			return m_link->canConnect(node->getDataNode());
		} else if (auto link_inout = dynamic_cast<DataLinkInOut*>(c)) {
			return m_link->canConnect(link_inout->m_link);
		}
		return false;
	}

	void connect(Connectable * c) override {
		if (auto node = dynamic_cast<DataNodeGui*>(c)) {
			m_link->connect(node->getDataNode());
		} else if (auto link_inout = dynamic_cast<DataLinkInOut*>(c)) {
			m_link->connect(link_inout->m_link);
		}
	}

	void draw_links(FlowView * ) override {
		if (m_link->getLinked() == NULL) return;

		GuiPinData * pin_in = m_link->internalData().get<PinIn>();
		if (pin_in == NULL) return;

		PinOut * pin_out = m_link->getLinked()->internalData().get<PinOut>();
		if (pin_out == NULL) return;

		ImColor color_link(255,255,255);
		ImColor color_link_noCallBack(100,100,100);
		if(m_link->hasOption(core::LinkOption::NO_CALLBACK))
			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link_noCallBack, 2.0f);
		else
			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);

	}

	void disconnect() override
	{
		m_link->disconnect();
	}

	core::BaseDataLinkInOut* getLink()
	{
		return m_link;
	}

	const std::type_info & getTypeInfo() const { return m_link->getTypeInfo(); }

private:
	core::BaseDataLinkInOut * m_link;
	ed::LinkId m_linkID;
};


class DataLinkIn : public DataLinkGui {
public:

    DataLinkIn(core::BaseDataLinkIn * l)
    : m_link(l)
    , m_linkID(this) {}

    float draw(FlowView * fw,unsigned ) override {
        float calc = ImGui::CalcTextSize(m_link->getName().c_str()).x;

        PinIn * pin_in = m_link->internalData().get_or_create<PinIn>(this);

        pin_in->draw(fw,!(m_link->hasOption(core::LinkOption::NO_CALLBACK)));
        ImGui::SameLine(0);
        ImGui::Text(m_link->getName().c_str());

        return calc;
    }

    void draw_links(FlowView * ) override {
        if (m_link->getLinked() == NULL) return;

        GuiPinData * pin_in = m_link->internalData().get<PinIn>();

        if (pin_in == NULL) return;

        PinOut * pin_out = m_link->getLinked()->internalData().get<PinOut>();

        if (pin_out == NULL) return;

        ImColor color_link(255,255,255);
        ImColor color_link_noCallBack(100,100,100);
		if(m_link->hasOption(core::LinkOption::NO_CALLBACK))
        	ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link_noCallBack, 2.0f);
		else
			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);

    }

    bool canConnect(Connectable * c) override {
        if (auto node = dynamic_cast<DataNodeGui*>(c)) {
            return m_link->canConnect(node->getDataNode());
        } else if (auto link_inout = dynamic_cast<DataLinkInOut*>(c)) {
			return m_link->canConnect(link_inout->getLink());
		}
        return false;
    }

    void connect(Connectable * c) override {
        if (auto node = dynamic_cast<DataNodeGui*>(c)) {
            m_link->connect(node->getDataNode());
        } else if (auto link_inout = dynamic_cast<DataLinkInOut*>(c)) {
			m_link->connect(link_inout->getLink());
		}
    }

    void disconnect() override {
        m_link->disconnect();
    }

    const std::type_info & getTypeInfo() const { return m_link->getTypeInfo(); }

private:
    core::BaseDataLinkIn * m_link;
    ed::LinkId m_linkID;
};

class DataLinkOut : public DataLinkGui {
public:

    DataLinkOut(core::BaseDataLinkOut * l)
    : m_link(l)
    , m_linkID(this) {}

    float draw(FlowView * fw,unsigned size) override {
        float calc = ImGui::CalcTextSize(m_link->getName().c_str()).x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size - calc - 50);

        PinOut * pin_out = m_link->internalData().get_or_create<PinOut>(this);

        ImGui::Text(m_link->getName().c_str());
        ImGui::SameLine(0);
        pin_out->draw(fw,!(m_link->hasOption(core::LinkOption::NO_CALLBACK)));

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

    void draw_links(FlowView * ) override {
        if (m_link->getLinked() == NULL) return;

        GuiPinData * pin_out = m_link->internalData().get<PinOut>();

        if (pin_out == NULL) return;

        PinIn * pin_in = m_link->getLinked()->internalData().get<PinIn>();

        if (pin_in == NULL) return;

		ImColor color_link(255,255,255);
		ImColor color_link_noCallBack(100,100,100);
		if(m_link->hasOption(core::LinkOption::NO_CALLBACK))
			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link_noCallBack, 2.0f);
		else
			ed::Link(m_linkID,pin_in->getId(),pin_out->getId(),color_link, 2.0f);

	}

    const std::type_info & getTypeInfo() const { return m_link->getTypeInfo(); }

private:
   core::BaseDataLinkOut * m_link;
    ed::LinkId m_linkID;
};



class NodeTaskGui : public BaseNodeGui {
public:

    NodeTaskGui(core::TaskNode * node)
    : m_node(node) {
        m_show_temrinal = false;
    }

    virtual ~NodeTaskGui() { }

    void draw(FlowView * fw) override {
        auto size = ed::GetNodeSize(getId());

        auto alpha = fw->getAlpha();
//        ed::PushStyleColor(ed::StyleColor_NodeBg, Color);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);

		NodeTaskGui* data = m_node->internalData().get<BaseNodeGui,NodeTaskGui>();
        ed::SetNodePosition(getId(),ImVec2(data->getPosition()[0],data->getPosition()[1]));

        ed::BeginNode(m_ID);


		std::string taskType = std::string("TaskNode<") + m_node->getClassName() + std::string(">");


        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - ImGui::CalcTextSize(m_node->getName().c_str()).x * 0.5 - 10);
		ImGui::TextUnformatted(m_node->getName().c_str());
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + size.x * 0.5f - ImGui::CalcTextSize(taskType.c_str()).x * 0.5 - 10);
		ImGui::TextUnformatted(taskType.c_str());

        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(size.x - 15, 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Spacing();

//        ImGui::BeginChild("input", ImVec2(100, 100),ImGuiWindowFlags_NoMove|ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoScrollbar);
//        ImGui::BeginColumns("pins",2,ImGuiOldColumnFlags_GrowParentContentsSize|ImGuiOldColumnFlags_NoResize);

        float sz_inout = 0;

        for (auto it=m_node->getInOutputLinks().cbegin();it!=m_node->getInOutputLinks().cend();it++) {
           core::BaseDataLinkInOut * link = *it;
            DataLinkGui * data_link = link->internalData().get_or_create<DataLinkGui,DataLinkInOut>(link); //!SEG FAULT
            float calc = data_link->draw(fw,size.x);
            sz_inout = std::max(sz_inout,calc);
        }

        auto pos = ImGui::GetCursorPos();

        float sz_in = 0;
        for (auto it=m_node->getInputLinks().cbegin();it!=m_node->getInputLinks().cend();it++) {
           core::BaseDataLinkIn * link = *it;
            DataLinkGui * data_link = link->internalData().get_or_create<DataLinkGui,DataLinkIn>(link);
            float calc = data_link->draw(fw,size.x);
            sz_in = std::max(sz_in,calc);
        }

        ImGui::SetCursorPosY(pos.y);
        float sz_out = 0;
        for (auto it=m_node->getOutputLinks().cbegin();it!=m_node->getOutputLinks().cend();it++) {
           core::BaseDataLinkOut * link = *it;
            DataLinkOut * data_link = link->internalData().get_or_create<DataLinkGui,DataLinkOut>(link);
            float calc = data_link->draw(fw,size.x);
            sz_out = std::max(sz_out,calc);
        }

        ImGui::SetCursorPos(pos);
        ImGui::Dummy(ImVec2(std::max(sz_in+sz_out+100,sz_inout+70),1));

        ed::EndNode();

        ImGui::PopStyleVar();
    }


    void draw_links(FlowView * fw) override {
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
            DataLinkOut * data_link = link->internalData().get_or_create<DataLinkGui,DataLinkOut>(link);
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

    void dragAction(FlowView * /*fw*/) override {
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

