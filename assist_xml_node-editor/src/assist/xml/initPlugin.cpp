#include <assist/core/model/Base.h>
#include <assist/xml/XMLFactory.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/xml/BaseNodeGui.h>
#include <assist/xml/NodeEditor.h>
#include <assist/xml/NodeView.h>
#include <assist/xml/GroupNodeGui.h>

namespace assist::xml {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    XMLFactory::add<visual::BaseNodeGui>(&save,&load);
    XMLFactory::add<visual::NodeEditor>(&save,&load);
    XMLFactory::add<visual::NodeView>(&save,&load);
    XMLFactory::add<visual::GroupNodeGui>(&save,&load);

}

}
