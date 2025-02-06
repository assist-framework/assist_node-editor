#include <assist/visual/NodeGuiFactory.h>
//#include <assist/core/data/Data.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/drawing/NodeTaskGui.h>
#include <assist/visual/drawing/DataNodeGui.h>
#include <assist/visual/drawing/GroupNodeGui.h>

namespace assist::visual {

int registerAssist = NodeGuiFactory::RegisterClass()
.add<core::BaseDataNode,DataNodeGui>()
.add<core::TaskNode,NodeTaskGui>()
.add<core::GroupNode,GroupNodeGui>();

}
