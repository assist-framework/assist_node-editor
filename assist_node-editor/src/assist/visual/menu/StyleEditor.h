#pragma once

#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/MenuNodeView.h>

namespace assist::visual::menu {

class StyleEditor : public BaseMenuNodeEditor {
public:

    StyleEditor();

    void draw(NodeView * );

    const char * name() const override { return "Style"; }

};

}
