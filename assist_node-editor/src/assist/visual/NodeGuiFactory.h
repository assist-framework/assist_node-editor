#pragma once

#include <assist/core/factory/TreeFactory.h>
#include <assist/core/helper/BackTrace.h>

namespace assist::visual {

class NodePinGui;
class BaseNodeGui;

struct PinFactoryTag {

    static visual::NodePinGui* defaultHandler(void * /*data*/, const std::type_info & runtime_type) {
        std::cerr << "[PinFactoryTag] : Cannot find handler for type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type)
                  << std::endl;
        core::helper::BackTrace::dump(10);
        return NULL;
    }

};

using PinFactory = assist::core::TreeFactory<PinFactoryTag,visual::NodePinGui*>;


struct BlockPositionTag{
    static void defaultHandler(void * , const std::type_info & /*runtime_type*/) {
        // std::cerr << "[BlockPositionFactory] : Cannot find handler for type "
        //           << core::helper::NameDecoder::decodeFullName(runtime_type)
        //           << std::endl;
    }
};

typedef core::TreeFactory<BlockPositionTag, void> BlockPositionFactory;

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
