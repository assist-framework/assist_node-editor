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
class MenuNodeView;

class BaseMenuNodeEditor {
    friend class MenuNodeView;
public:
    typedef std::shared_ptr<BaseMenuNodeEditor> SPtr;

    //during menu draw
    virtual void draw() = 0;

    //During Node Editor
    virtual void preDraw() {}

    //During Node Editor
    virtual void drawInNodeED() {}

    //During Node Editor
    virtual void postDraw() {}

    virtual const char * name() const = 0;

    virtual const std::string className() const { return assist::core::helper::NameDecoder::decodeClassName(typeid(*this)); }

    virtual void loadFromXml(core::helper::TreeElement::SPtr ) {}

    virtual void saveToXml(core::helper::TreeElement::SPtr ) {}

    NodeView * getView();

protected:
    MenuNodeView * m_menu;
};

class MenuNodeView {
public:

    MenuNodeView(NodeView * owner);

    void draw_menu();

    void preDraw();

    void drawInNodeED();

    void postDraw();

    template<class T>
    static inline int addMenu(int id = typeid(T).hash_code()) {
        return addMenu(id,[](){ return BaseMenuNodeEditor::SPtr(new T()); });
    }

    void loadFromXml(core::helper::TreeElement::SPtr menu) {
        m_shareLoad = menu;
        for (unsigned i=0;i<menu->childs().size();i++) {
            if (menu->childs()[i]->Value() == "MenuNodeView") {
                menu->childs()[i]->getAttribute("width",m_leftPaneWidth);
                menu->removeChild(menu->childs()[i]);
                break;
            }
        }

//        for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
//            for (unsigned j=0;j<menu->childs().size();j++) {
//                if (menu->childs()[j]->Value() == it->second->className()) {
//                    it->second->loadFromXml(menu->childs()[j]);
//                    menu->removeChild(menu->childs()[j]);
//                    break;
//                }
//            }
//        }
    }

    void saveToXml(core::helper::TreeElement::SPtr menu) {
        core::helper::TreeElement::SPtr submenu = core::helper::TreeElement::create("MenuNodeView");
        submenu->setAttribute("width",m_leftPaneWidth);
        menu->insertEndChild(submenu);

        for (auto it=m_menu.cbegin();it!=m_menu.cend();it++) {
            core::helper::TreeElement::SPtr submenu = core::helper::TreeElement::create(it->second->className());

            it->second->saveToXml(menu);

            if (submenu->childs().size() || submenu->attributes().size())
                menu->insertEndChild(submenu);
        }

    }

    void setWidth(float w) { m_leftPaneWidth = w; }

    float getWidth() { return m_leftPaneWidth; }

    inline NodeView * getView() { return m_owner; }

private:
    NodeView * m_owner;
    float m_leftPaneWidth,m_rightPaneWidth;
    core::helper::TreeElement::SPtr m_shareLoad;
    std::map<size_t,BaseMenuNodeEditor::SPtr> m_menu;

    void ShowMenu();

    static int addMenu(size_t id, std::function<BaseMenuNodeEditor::SPtr()> f);

    void initFromXml(BaseMenuNodeEditor * menu) {
        if (m_shareLoad == NULL) return;

        for (auto it = m_shareLoad->childs().cbegin();it!=m_shareLoad->childs().cend();it++) {
            if ((*it)->Value() == menu->className()) {
                menu->loadFromXml(*it);
                m_shareLoad->removeChild(*it);
                return;
            }
        }
    }
};

}
