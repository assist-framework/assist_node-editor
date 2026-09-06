#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/gui/NodeView.h>
#include <assist/visual/gui/SplitNodeView.h>

namespace assist::visual {

int ContextInspectorInt = CustomGUIFactory::RegisterClass()
.add<NodeView>(NodeView::getDescription())
.add<SplitNodeView>(SplitNodeView::getDescription());

}
