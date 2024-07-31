#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/XmlLoader.h>
#include <assist/core/model/links/Params.h>

namespace assist::visual {

class NodeView;
class MainWindow;

class BaseMenuNodeEditor : public core::ParametricObject {
public:
    typedef std::shared_ptr<BaseMenuNodeEditor> SPtr;

    //during menu draw
    virtual void draw(NodeView * view) = 0;

    //During Node Editor
    virtual void preDraw(NodeView * ) {}

    //During Node Editor
    virtual void drawInNodeED(NodeView * ) {}

    //During Node Editor
    virtual void postDraw(NodeView * ) {}

    virtual const char * name() const = 0;

    virtual const std::string className() const { return assist::core::helper::NameDecoder::decodeClassName(typeid(*this)); }

    virtual void loadFromXml(core::helper::TreeElement::SPtr ) {}

    virtual void saveToXml(core::helper::TreeElement::SPtr ) {}

};

class MenuNodeView {
public:

    MenuNodeView();

    void draw_menu(NodeView * view);

    void preDraw(NodeView * view);

    void drawInNodeED(NodeView * v);

    void postDraw(NodeView * v);

    template<class T>
    static inline int addMenu(int id = typeid(T).hash_code()) {
        return addMenu(id,[](){ return BaseMenuNodeEditor::SPtr(new T()); });
    }

    void loadFromXml(core::helper::TreeElement::SPtr menu) {
        for (unsigned i=0;i<menu->childs().size();i++) {
            if (menu->childs()[i]->Value() == "MenuNodeView") {
                menu->getAttribute("width",m_leftPaneWidth);
                menu->removeChild(menu->childs()[i]);
                break;
            }
        }

        for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
            for (unsigned j=0;j<menu->childs().size();j++) {
                if (menu->childs()[j]->Value() == it->second->className()) {


                    for (auto attr = menu->childs()[j]->attributes().cbegin();attr != menu->childs()[j]->attributes().cend(); attr++) {
                        it->second->setAttribute(attr->first,attr->second);
                    }

                    it->second->loadFromXml(menu->childs()[j]);

                    menu->removeChild(menu->childs()[j]);
                    break;
                }
            }
        }
    }

    void saveToXml(core::helper::TreeElement::SPtr menu) {
        core::helper::TreeElement::SPtr submenu = core::helper::TreeElement::create("MenuNodeView");
        submenu->setAttribute("width",m_leftPaneWidth);
        menu->insertEndChild(submenu);

        for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
            core::helper::TreeElement::SPtr submenu = core::helper::TreeElement::create(it->second->className());

            for (auto attr = it->second->getParams().cbegin();attr != it->second->getParams().cend(); attr++) {
                (*attr)->save(submenu);
            }

            it->second->saveToXml(menu);

            if (submenu->childs().size() || submenu->attributes().size())
                menu->insertEndChild(submenu);
        }

    }

    void setWidth(float w) { m_leftPaneWidth = w; }

    float getWidth() { return m_leftPaneWidth; }

private:
    float m_leftPaneWidth,m_rightPaneWidth;
    core::helper::TreeElement::SPtr m_loaded;
    std::map<size_t,BaseMenuNodeEditor::SPtr> m_menu;

    void ShowMenu(NodeView * view);

    static int addMenu(size_t id, std::function<BaseMenuNodeEditor::SPtr()> f);
};

}
