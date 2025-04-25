#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <assist/core/helper/NameDecoder.h>

namespace assist::visual {

class NodeView;
class MainWindow;
class MenuNodeView;

class BaseMenuNodeEditor {
    friend class MenuNodeView;
public:
    typedef std::shared_ptr<BaseMenuNodeEditor> SPtr;

    //during menu draw
    virtual void draw(NodeView * ) = 0;

    //During Node Editor
    virtual void preDraw(NodeView * ) {}

    //During Node Editor
    virtual void drawInNodeED(NodeView * ) {}

    //During Node Editor
    virtual void postDraw(NodeView * ) {}

    virtual const char * name() const = 0;

    virtual const std::string className() const { return assist::core::helper::NameDecoder::decodeClassName(typeid(*this)); }

protected:
    MenuNodeView * m_menu;
};

class MenuNodeView {
public:

    MenuNodeView();

    void draw_menu(NodeView * v);

    void preDraw(NodeView * v);

    void drawInNodeED(NodeView * v);

    void postDraw(NodeView * v);

    template<class T>
    static inline int addMenu(int id = typeid(T).hash_code()) {
        return addMenu(id,[](){ return BaseMenuNodeEditor::SPtr(new T()); });
    }

    void setWidth(float w) { m_leftPaneWidth = w; }

    float getWidth() { return m_leftPaneWidth; }

    const std::map<size_t,BaseMenuNodeEditor::SPtr> & getMenu() { return m_menu; }

private:
    float m_leftPaneWidth,m_rightPaneWidth;
    std::map<size_t,BaseMenuNodeEditor::SPtr> m_menu;

    void ShowMenu(NodeView *v);

    static int addMenu(size_t id, std::function<BaseMenuNodeEditor::SPtr()> f);
};

}
