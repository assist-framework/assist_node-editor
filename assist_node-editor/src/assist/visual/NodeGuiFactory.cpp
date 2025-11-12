#include <assist/visual/NodeGuiFactory.h>
//#include <assist/core/data/Data.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/TaskNodeGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>
#include <assist/core/model/nodes/SimpleTaskNode.h>

namespace assist::visual {

BaseNodeGui::SPtr NodeGuiFactory::create(core::BaseNode * d) {
    auto node = d;
    if (!node) return NULL;

    BaseNodeGui::SPtr gui = node->internalData().get<BaseNodeGui>();
    if (gui) return gui;

    for (unsigned i=0;i<getFactory()->m_creators.size();i++) {
        if (getFactory()->m_creators[i]->canCreate(node)) {
            auto new_gui = getFactory()->m_creators[i]->create(node);
            if (new_gui) node->internalData().set<BaseNodeGui>(new_gui);
            return new_gui;
        }
    }

    if (! gui) {
        if (auto n = dynamic_cast<core::BaseDataNode*>(node)) {
            gui = DataNodeGui::SPtr(new DataNodeGui(n));
            if (gui) node->internalData().set<BaseNodeGui>(gui);
            return gui;
        } else if (auto n = dynamic_cast<core::TaskNode*>(node)) {
            gui = NodeTaskGui::SPtr(new NodeTaskGui(n));
            if (gui) node->internalData().set<BaseNodeGui>(gui);
            return gui;
            //     } else if (core::GroupNode::SPtr g = std::dynamic_pointer_cast<core::GroupNode>(node)) {
            //         gui = GroupNodeGui::SPtr(new GroupNodeGui(g));
            //         if (gui) node->internalData().set<BaseNodeGui>(gui);
        } else if (auto n = dynamic_cast<core::TaskNode*>(node)) {
            gui = NodeTaskGui::SPtr(new NodeTaskGui(n));
            if (gui) node->internalData().set<BaseNodeGui>(gui);
            return gui;
            //     } else if (core::GroupNode::SPtr g = std::dynamic_pointer_cast<core::GroupNode>(node)) {
            //         gui = GroupNodeGui::SPtr(new GroupNodeGui(g));
            //         if (gui) node->internalData().set<BaseNodeGui>(gui);
        }
    }

    return NULL;
}

int simpleGui = NodeGuiFactory::RegisterClass()
.add<core::SimpleTaskNode,NodeTaskGui>();

}
