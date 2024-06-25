#pragma once

#include <string>
#include <vector>
#include <map>

#include <assist/core/model/TaskNode.h>
#include <assist/core/type/Vec.h>

namespace assist::visual {

class NodeView;

class ParamEditor {
public:

    ParamEditor();

    void draw(NodeView *);

private:
    Vec4f m_color;
    char m_buf[256];
};

}
