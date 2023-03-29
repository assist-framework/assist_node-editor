#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/DataNode.h>

#include <assist/core/visual/FlowView.h>
#include <assist/core/visual/drawing/BaseNodeGui.h>
#include <assist/core/visual/drawing/PinGui.h>
#include <assist/core/visual/WidgetFactory.h>
#include <imgui_node_editor_internal.h>
#include <imgui_node_editor_internal.inl>

namespace assist::visual {

//    std::string getName() override { return m_data->getName(); }



class DataNodeGui : public BaseNodeGui, public Connectable {
public:

    class ResizeArea : public BaseNodeGui {
    public:

        ResizeArea(DataNodeGui * node)
        : m_node(node)
		, m_savedSizeApplied(false)
		{}

        virtual core::BaseNode * getNode() { return m_node->m_data; }

        void draw(FlowView * fw) override {
            const float RESIZE_PADDING = fw->getResizePadding();

            ed::SetNodePosition(getId(), ed::GetNodePosition(m_node->getId())+ ImVec2(-RESIZE_PADDING,-RESIZE_PADDING));

            ed::PushStyleColor(ed::StyleColor_NodeBg, ImColor(0, 0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, 1.0);
            ed::BeginNode(m_ID);

            auto & builder = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(fw->getEditor())->GetNodeBuilder();
            builder.m_IsGroup = true;

            double w = std::max(builder.m_CurrentNode->m_GroupBounds.GetSize().x,m_minimum_size.x + 20);
            double h = std::max(builder.m_CurrentNode->m_GroupBounds.GetSize().y,m_minimum_size.y );

			if(!m_savedSizeApplied) //To apply saved size if loaded from view file
			{
				w = std::max(w, m_node->getSize()[0]);
				h = std::max(h, m_node->getSize()[1]);
				m_savedSizeApplied = true;
			}

            ImVec2 size_resize(w ,h);

            ImVec2 posHeader = ImGui::GetCursorScreenPos();
            ImGui::Dummy(size_resize);
            builder.m_GroupBounds = ImRect(posHeader, posHeader + size_resize);
            builder.m_GroupBounds.Floor();

            ed::EndNode();
            ImGui::PopStyleVar();
            ed::PopStyleColor();

			m_node->resize(w,h);
			this->resize(ed::GetNodeSize(m_ID));
		}

        void setMinimumSize(const ImVec2 & s) {
            m_minimum_size = s;
        }

        void draw_links(FlowView * ) {}

		void resize(ImVec2 size) {
			m_size = Vec2d(size.x,size.y);
		}

		double width() { return m_size[0]; }

		double height() { return m_size[1]; }

        DataNodeGui * m_node;
        ImVec2 m_minimum_size;
		bool m_savedSizeApplied;
		Vec2d m_size;
    };

    DataNodeGui(core::BaseDataNode * node, ImColor color = ImColor(100, 20, 20))
    : m_data(node)
//    , m_input(this)
//    , m_output(this)
    , m_resize(this)
    , Color(color)
	, d_size(initParams(&d_size,Vec2d(0,0),"size","Position of the gui node"))
	{}


    void draw(FlowView * fw) override {
        auto alpha = fw->getAlpha();
        ed::PushStyleColor(ed::StyleColor_NodeBg, Color);
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);


        if (ed::IsNodeSelected(m_resize.getId())) {
            ed::SelectNode(getId(),true);
            ed::DeselectNode(m_resize.getId());
        }

        auto& editorStyle = ed::GetStyle();
        const ImVec4 & NODE_PADDING = editorStyle.NodePadding;

        const float RESIZE_PADDING = fw->getResizePadding();

        ed::BeginNode(m_ID);

		ed::SetNodePosition(getId(), ImVec2(getPosition()[0],getPosition()[1]));
        ImVec2 pos = ImGui::GetCursorPos();

        std::string templateName = "<" + m_data->getTemplateName() + ">";
        double class_template_size = ImGui::CalcTextSize(m_data->getClassName().c_str()).x + ImGui::CalcTextSize(templateName.c_str()).x;

        double name_size = ImGui::CalcTextSize(m_data->getName().c_str()).x;

        PinIn * pin_in = m_data->internalData().get_or_create<PinIn>(this);
        PinOut * pin_out = m_data->internalData().get_or_create<PinOut>(this);

        //pins
        pin_in->draw(fw);
        ImGui::SetCursorPos(ImVec2(pos.x + (m_resize.width() - 40 - RESIZE_PADDING - NODE_PADDING.z),pos.y));
        pin_out->draw(fw);

        //text
		ImGui::SetCursorPos(ImVec2(pos.x + m_resize.width() * 0.5 - name_size * 0.5 - RESIZE_PADDING,pos.y));
		ImGui::TextUnformatted(m_data->getName().c_str());
        ImGui::SetCursorPos(ImVec2(pos.x + m_resize.width() * 0.5 - class_template_size * 0.5 - RESIZE_PADDING,pos.y+15));
        ImGui::TextUnformatted((m_data->getClassName()+templateName).c_str());



        ImGui::GetWindowDrawList()->AddRectFilled(
            ImGui::GetCursorScreenPos(),
            ImGui::GetCursorScreenPos() + ImVec2(m_resize.width() - 16 - RESIZE_PADDING - RESIZE_PADDING, 0),
            ImColor(250, 250, 250), ImGui::GetTextLineHeight() * 0.25f);

        ImGui::Spacing();


        ImVec2 posHeader = ImGui::GetCursorScreenPos();
        ImVec2 posWidgetHeader = ImGui::GetCursorPos();
        double header_height = posHeader.y - pos.y + RESIZE_PADDING + RESIZE_PADDING;


        double padding_width = std::max(class_template_size,name_size) + 80 - NODE_PADDING.x - NODE_PADDING.z;
        double padding_height = m_resize.height() - (header_height + 16);

        m_resize.setMinimumSize(ImVec2(padding_width+RESIZE_PADDING+RESIZE_PADDING,header_height));
        ImGui::Dummy(ImVec2(m_resize.width()-RESIZE_PADDING-RESIZE_PADDING- NODE_PADDING.x - NODE_PADDING.z,padding_height));

        if (padding_height > 0) {
            auto widget = m_data->internalData().get<WidgetData>();

            if (widget==NULL) {
                widget = WidgetFactory::getFactory()->create(m_data);
                m_data->internalData().set<WidgetData>(widget);
            }


            double widget_width = m_resize.width() - 24 - ImGui::CalcTextSize("  ").x - RESIZE_PADDING - RESIZE_PADDING;
            double rect_width = m_resize.width() - 16 - RESIZE_PADDING - RESIZE_PADDING;
            double widget_height = padding_height;
            ImGui::GetWindowDrawList()->AddRectFilled(posHeader,posHeader + ImVec2(rect_width, widget_height),
                ImColor(250, 0, 50), ImGui::GetTextLineHeight() * 0.25f);

            ImGui::SetCursorPos(posWidgetHeader+ImVec2(ImGui::CalcTextSize(" ").x+4,0)) ;
//            ImGui::BeginChild("widget",ImVec2(widget_width,widget_height),true);
            widget->draw(widget_width,widget_height);
//            ImGui::EndChild();
        }


        ed::EndNode();
        ImGui::PopStyleVar();
        ed::PopStyleColor();


        m_resize.draw(fw);

    }

    void draw_links(FlowView * ) {}

    core::BaseNode * getNode() override { return m_data; }

    core::BaseDataNode * getDataNode() { return m_data; }

    void dragAction(FlowView * /*fw*/) override {
        auto pos = ed::GetNodePosition(getId());
        setPosition(pos.x,pos.y);
    }

    void resizeAction(FlowView * /*fw*/) override {}

    void selectAction(FlowView * /*fw*/) override {}

    bool canConnect(Connectable * c) override {
        if (dynamic_cast<DataLinkGui*>(c))
            return c->canConnect(this);
        return false;
    }

    void connect(Connectable * c) override {
        if (dynamic_cast<DataLinkGui*>(c))
            c->connect(this);
    }

    const std::type_info & getTypeInfo() const { return m_data->getTypeInfo(); }

	void resize(double w,double h) {
		d_size.setValue(Vec2d(w,h));
	}
	void resize(ImVec2 size) {
		d_size.setValue(Vec2d(size.x,size.y));
	}

	double width() { return d_size.getValue()[0]; }

	double height() { return d_size.getValue()[1]; }
	const Vec2d & getSize() {
		return d_size.getValue();
	}


private:
    core::BaseDataNode * m_data;
//    PinIn m_input;
//    PinOut m_output;
    ResizeArea m_resize;
    ImColor Color;
	core::Params<Vec2d> d_size;

};

}

