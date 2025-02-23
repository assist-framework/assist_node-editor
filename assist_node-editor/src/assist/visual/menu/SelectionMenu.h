#pragma once

#include <assist/visual/NodeView.h>

namespace assist::visual::menu {

class SelectionMenu : public BaseMenuNodeEditor {
public:

    void draw(NodeView * );

    const char * name() const override { return "Selection"; }
};

}
