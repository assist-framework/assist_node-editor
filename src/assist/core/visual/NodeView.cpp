#include <assist/core/visual/custom_gui/CustomGUIFactory.h>
#include <assist/core/visual/NodeView.h>
//#include <assist/core/visual/ContextInspector.h>
#include <assist/core/visual/custom_gui/CustomGUIFactory.h>






namespace assist::visual
{
	int NodeViewINT = CustomGUIFactory::RegisterClass().add<NodeView>("NodeView");
}


namespace assist::visual
{
	int ContextInspectorInt = CustomGUIFactory::RegisterClass()
			.add<NodeView>("NodeView");
};
