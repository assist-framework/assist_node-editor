#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/core/model/Context.h>
#include <assist/visual/NodeGuiFactory.h>

namespace assist::visual {

class UpdateLayout {
public:

    struct PreparedSubGraph
    {
        std::vector<BaseNodeGui*> nodes;
        std::vector<std::pair<BaseNodeGui*, BaseNodeGui*>> links;
    };


    static void update_layout(core::ContainerContext * ctx,int iterations = 8);

    static std::vector<PreparedSubGraph> buildPreparedSubGraphs(core::ContainerContext* ctx);

    static Vec2d getNodeSize(BaseNodeGui* gui);

};

}
