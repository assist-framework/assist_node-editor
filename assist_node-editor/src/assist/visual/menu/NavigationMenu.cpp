#include <assist/visual/menu/NavigationMenu.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>

namespace assist::visual::menu {

namespace {
bool hasFrame(const visual::InspectorContext& context) {
    return context.view_object != nullptr;
}
void drawFrame(const visual::InspectorContext& context) {
    NavigationMenu::drawFrameParameters(static_cast<BaseNodeGui*>(context.view_object));
}
int frame_inspector_registration = visual::register_inspector_tab(
    "node-editor", "Frame", &hasFrame, &drawFrame);
}

//Force id to 1 to show in second
int navigation_menu = MenuNodeView::addMenu<NavigationMenu>(0);

}
