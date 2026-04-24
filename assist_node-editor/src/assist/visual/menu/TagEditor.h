#pragma once

#include <string>
#include <vector>
#include <map>

#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/type/Vec.h>
#include <assist/visual/MenuNodeView.h>

namespace assist::visual::menu {

class TagEditor : public BaseMenuNodeEditor {
public:

    TagEditor();

    void draw(NodeView * view) override;

    const char * name() const override { return "Tag"; }

private:
    Vec4f m_color;
    char m_buf[256];
};

}
