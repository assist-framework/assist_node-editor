#pragma once

#include <assist/visual/drawing/BaseNodeGui.h>
#include <assist/core/factory/TreeFactory.h>

namespace assist::visual {

struct NodeGuiFactoryTag{

    static visual::BaseNodeGui* defaultHandler(void * /*data*/, const std::type_info & runtime_type) {
        std::cerr << "[NodeGuiFactoryTag] : Cannot find handler for type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type)
                  << std::endl;

        return NULL;
    }
};

// Factory pour le SAVE de n’importe quel type T
using NodeGuiFactory = assist::core::TreeFactory<
    NodeGuiFactoryTag,    // Tag unique
    BaseNodeGui*    // RETURN
>;

}
