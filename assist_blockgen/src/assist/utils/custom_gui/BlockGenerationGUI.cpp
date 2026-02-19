#include <assist/utils/custom_gui/BlockGenerationGUI.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>

namespace assist::visual::imgui {

int BlockGenerationGUIInt = visual::CustomGUIFactory::RegisterClass()
.add<BlockGenerationGUI>("Custom gui to inspect registered factories")
;

}
