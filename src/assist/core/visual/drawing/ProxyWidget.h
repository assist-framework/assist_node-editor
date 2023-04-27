#pragma once

#include <assist/core/visual/FlowView.h>

#include <string>
#include <vector>
#include <map>
#include <algorithm>

#include <assist/core/model/DataNode.h>
#include <assist/core/ObjectFactory.h>
#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

namespace assist::visual {

class ProxyWidget : public core::InternalDataContainer::InternalData {
public:

    ProxyWidget(core::BaseDataNode * node)
    : m_node(node)
    , m_need_draw(false) {}

    void renderToTexture() {


		if (!m_need_draw) return;
        if (m_width<=0) return;
        if (m_height<=0) return;

        auto widget = m_node->internalData().get<WidgetData>();
        if (widget==NULL) {
            widget = WidgetFactory::getFactory()->create(m_node);
            if (widget == NULL) return;
            m_node->internalData().set<WidgetData>(widget);
        }

        auto view_rect = reinterpret_cast<ax::NodeEditor::Detail::EditorContext*>(ed::GetCurrentEditor())->GetViewRect();

        if (((m_pos_x>view_rect.Min.x) &&
             (m_pos_x<view_rect.Max.x) &&
             (m_pos_y>view_rect.Min.y) &&
             (m_pos_y<view_rect.Max.y)) ||
            ((m_pos_x+m_width>view_rect.Min.x) &&
             (m_pos_x+m_width<view_rect.Max.x) &&
             (m_pos_y+m_height>view_rect.Min.y) &&
             (m_pos_y+m_height<view_rect.Max.y))) {

            double pos_x = (m_pos_x-view_rect.Min.x)/ed::GetCurrentZoom()+8;
            double pos_y = ed::CanvasToScreen(ImVec2(m_pos_x,m_pos_y)).y ;
            double width = m_width/ed::GetCurrentZoom();
            double height = m_height/ed::GetCurrentZoom();

            ImVec2 posNow = ImGui::GetCursorPos();
            ImGui::SetCursorPos(ImVec2(pos_x,pos_y));
            std::string child_name = m_node->getName() + std::string("Proxy");
            ImGui::BeginChild(child_name.c_str(), ImVec2(width,height));

			ImGui::SetWindowFontScale(1/ed::GetCurrentZoom());

            widget->draw(width,height);
			ImGui::SetWindowFontScale(1);

            ImGui::EndChild();
            ImGui::SetCursorPos(posNow) ;
        }

        m_need_draw = false;
    }

    void setPos(double x,double y) {
        m_pos_x = x;
        m_pos_y = y;
    }

    void setSize(double w,double h) {
        m_width = w;
        m_height = h;
    }

    inline void activate() {
        m_need_draw = true;
    }

private:
    core::BaseDataNode * m_node;
    double m_pos_x,m_pos_y;
    double m_width,m_height;
    bool m_need_draw;
};

}
