#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/gui/NodeView.h>

namespace assist::visual {

int ContextInspectorInt = CustomGUIFactory::RegisterClass()
.add<NodeView>(NodeView::getDescription());

}
