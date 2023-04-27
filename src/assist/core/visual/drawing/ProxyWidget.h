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
    : m_node(node) {
//        glGenTextures(1, &m_imageTexture);
    }

    virtual ~ProxyWidget() {
//        glDeleteTextures(1,{&m_imageTexture});
    }

//    void drawAsTexture(double w,double h) {
//        double rect_width = m_resize.width() - 16 - RESIZE_PADDING - RESIZE_PADDING;
//        widget = WidgetFactory::getFactory()->create(m_data);
//        m_data->internalData().set<WidgetData>(widget);

//		double widget_width = m_resize.width() - 24 - ImGui::CalcTextSize("  ").x - RESIZE_PADDING - RESIZE_PADDING;
//		double rect_width = m_resize.width() - 16 - RESIZE_PADDING - RESIZE_PADDING;
//		double widget_height = padding_height;
//		ImGui::GetWindowDrawList()->AddRectFilled(posHeader,posHeader + ImVec2(rect_width, widget_height),
//		ImColor(250, 0, 50), ImGui::GetTextLineHeight() * 0.25f);

//        ImGui::SetCursorPos(posWidgetHeader+ImVec2(ImGui::CalcTextSize(" ").x+4,0)) ;

//        ImVec2 childPose = ImGui::GetCursorScreenPos();
//        ImGui::SetCursorScreenPos(childPose);
//        widget->draw(widget_width,widget_height);
//    }

    void renderToTexture() {
        auto widget = m_node->internalData().get<WidgetData>();
        if (widget==NULL) {
            widget = WidgetFactory::getFactory()->create(m_node);
            if (widget == NULL) return;
            m_node->internalData().set<WidgetData>(widget);
        }

        if (m_width<=0) return;
        if (m_height<=0) return;

        std::string child_name = m_node->getName() + std::string("Proxy");



//        glBindTexture(GL_TEXTURE_2D, m_imageTexture);

//        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB,  m_width, m_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

//        // Setup filtering parameters for display
//        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
//        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
////        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); // This is required on WebGL for non power-of-two textures
////        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); // Same


//        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_imageTexture, 0);

//        GLubyte clearColorByte[3] = {(unsigned char) 0,(unsigned char) 0,(unsigned char) 0};
//        GLuint clearColor[4] = {0,0,0,std::numeric_limits<GLuint>::max()};

//        glClearBufferuiv(GL_COLOR, 0, clearColor);
//        glClearTexImage(m_imageTexture, 0, GL_RGB, GL_UNSIGNED_BYTE, &clearColorByte);

//        std::cout << "RENDER " << m_node->getName() << " To texture with size = " << m_width << " " << m_height << std::endl;

        ImVec2 posNow = ImGui::GetCursorPos();
        ImGui::SetCursorPos(ImVec2(m_pos_x,m_pos_y));
        ImGui::BeginChild(child_name.c_str(), ImVec2(m_width,m_height));
        widget->draw(m_width,m_height);
        ImGui::EndChild();
        ImGui::SetCursorPos(posNow) ;

//        glBindTexture(GL_TEXTURE_2D, 0);
    }

    void setPos(double x,double y) {
        m_pos_x = x;
        m_pos_y = y;
    }

    void setSize(double w,double h) {
        m_width = w;
        m_height = h;
    }

//    inline unsigned getTextureWidth() { return m_width;}

//    inline unsigned getTextureHeight() { return m_height;}

//    inline GLuint getTextureId() { return m_imageTexture; }


private:
    core::BaseDataNode * m_node;
//    GLuint m_imageTexture;
    double m_pos_x,m_pos_y;
    double m_width,m_height;
};

}
