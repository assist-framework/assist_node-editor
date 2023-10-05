#pragma once

#include <assist/core/visual/custom_gui/BaseCustomGUI.h>

namespace assist::visual {

class NodeView;

class StyleEditor {
public:

    StyleEditor(NodeView * );

    void draw(NodeView * );

private:
    bool m_showStyleEditor;
    bool m_styleEditorChanded;
};

}
