#pragma once

#include <assist/visual/MenuNodeView.h>
#include <assist/visual/NodeEditor.h>

namespace assist::visual::menu {

class SelectionMenu : public BaseMenuNodeEditor {
public:

    void draw(BaseNodeViewer * ) override;

    const char * name() const override { return "Selection"; }
};

}
