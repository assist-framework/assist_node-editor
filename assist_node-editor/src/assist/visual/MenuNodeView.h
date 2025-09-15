#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/links/Params.h>

namespace assist::visual {

class NodeView;
class MainWindow;
class MenuNodeView;

class BaseMenuNodeEditor : public core::ParamsContainer {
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

    void update();

    void preDraw(NodeView * v);

    void showMenu(NodeView *v);

    void drawInNodeED(NodeView * v);

    void postDraw(NodeView * v);

    template<class T>
    static inline int addMenu(int id = typeid(T).hash_code()) {
        return addMenu(id,[](){ return BaseMenuNodeEditor::SPtr(new T()); });
    }

    const std::map<size_t,BaseMenuNodeEditor::SPtr> & getMenu() { return m_menu; }

private:
    std::map<size_t,BaseMenuNodeEditor::SPtr> m_menu;


    static int addMenu(size_t id, std::function<BaseMenuNodeEditor::SPtr()> f);
};

}
