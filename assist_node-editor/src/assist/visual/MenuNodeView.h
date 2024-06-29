#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>

namespace assist::visual {

class NodeView;
class MainWindow;

class BaseMenuNodeEditor {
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

private:
//    bool m_save_view;
    float m_menuWidth, m_rightPaneWidth;
    std::map<size_t,BaseMenuNodeEditor::SPtr> m_menu;
//    std::vector

//    SelectionInsight m_selectionPane;
//    ContextSelection m_contextSelection;
//    NodeLayout m_nodeLayout;
//    StyleEditor m_styleEditor;
//    NodeInsight m_node_insight;
//    ParamEditor m_param_editor;

//    bool m_showStyleEditor;
//    bool m_showGraphEdit;
//    bool m_showContextSelection;
//    bool m_showParamEditor;

    void ShowMenu(NodeView * view);

    static int addMenu(size_t id, std::function<BaseMenuNodeEditor::SPtr()> f);
};

}
