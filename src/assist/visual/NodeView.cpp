#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/NodeView.h>
//#include <assist/visual/ContextInspector.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>






namespace assist::visual
{
	int NodeViewINT = CustomGUIFactory::RegisterClass().add<NodeView>("NodeView");
}


namespace assist::visual
{
	int ContextInspectorInt = CustomGUIFactory::RegisterClass()
			.add<NodeView>("NodeView");
};
