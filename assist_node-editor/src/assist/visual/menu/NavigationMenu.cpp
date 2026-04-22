#include <assist/visual/menu/NavigationMenu.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>
#include <assist/visual/NodeView.h>

namespace assist::visual::menu {

//Force id to 1 to show in second
int navigation_menu = MenuNodeView::addMenu<NavigationMenu>(1);

}
