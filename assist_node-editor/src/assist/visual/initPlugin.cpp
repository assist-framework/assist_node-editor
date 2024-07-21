#include <chrono>
#include <mutex>
#include <filesystem>
#include <assist/visual/node-editor.h>
#include <assist/core/model/InternalData.h>
#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/visual/NodeEditor.h>

namespace assist::visual {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    core::Context::getRootContext()->internalData().get_or_create<NodeEditor>();
}

}
