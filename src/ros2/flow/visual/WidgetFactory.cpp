#include <ros2/flow/visual/WidgetFactory.h>

namespace ros2::flow::visual {

static WidgetFactory * s_factory = NULL;

WidgetFactory * WidgetFactory::getFactory() {
    if (s_factory == NULL) s_factory = new WidgetFactory();
    return s_factory;
}

}
